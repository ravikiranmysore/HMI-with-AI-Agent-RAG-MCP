#include "hmi_bridge.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QTemporaryDir>

#include <algorithm>
#include <cmath>

namespace {

QString gearToString(Gear g) {
    switch (g) {
        case Gear::Park: return QStringLiteral("P");
        case Gear::Reverse: return QStringLiteral("R");
        case Gear::Neutral: return QStringLiteral("N");
        case Gear::Drive: return QStringLiteral("D");
    }
    return QStringLiteral("P");
}

Gear stringToGear(const QString& s) {
    if (s == "R" || s == "Reverse") return Gear::Reverse;
    if (s == "N" || s == "Neutral") return Gear::Neutral;
    if (s == "D" || s == "Drive") return Gear::Drive;
    return Gear::Park;
}

QString screenToString(Screen s) {
    switch (s) {
        case Screen::Home: return QStringLiteral("Home");
        case Screen::Navigation: return QStringLiteral("Navigation");
        case Screen::Climate: return QStringLiteral("Climate");
        case Screen::Media: return QStringLiteral("Media");
        case Screen::Settings: return QStringLiteral("Settings");
        case Screen::Pairing: return QStringLiteral("Pairing");
        case Screen::Video: return QStringLiteral("Video");
    }
    return QStringLiteral("Home");
}

Screen stringToScreen(const QString& s) {
    if (s == "Navigation") return Screen::Navigation;
    if (s == "Climate") return Screen::Climate;
    if (s == "Media") return Screen::Media;
    if (s == "Settings") return Screen::Settings;
    if (s == "Pairing") return Screen::Pairing;
    if (s == "Video") return Screen::Video;
    return Screen::Home;
}

QString modeToString(DriveMode m) {
    switch (m) {
        case DriveMode::Eco: return QStringLiteral("Eco");
        case DriveMode::Normal: return QStringLiteral("Normal");
        case DriveMode::Sport: return QStringLiteral("Sport");
    }
    return QStringLiteral("Normal");
}

DriveMode stringToMode(const QString& s) {
    if (s == "Eco") return DriveMode::Eco;
    if (s == "Sport") return DriveMode::Sport;
    return DriveMode::Normal;
}

}  // namespace

HmiBridge::HmiBridge(QObject* parent)
    : QObject(parent), controller_(bus_, display_) {
    displayOutput_ = display_.last;

    // 100 ms control loop matching REQ-01.
    timer_.setInterval(100);
    connect(&timer_, &QTimer::timeout, this, &HmiBridge::tick);
    timer_.start();

    connect(&assistantProc_, &QProcess::finished, this,
            [this](int exitCode, QProcess::ExitStatus status) {
                assistantBusy_ = false;
                const QByteArray raw = assistantProc_.readAllStandardOutput().trimmed();
                const QByteArray err = assistantProc_.readAllStandardError().trimmed();
                assistantHasResponse_ = true;
                assistantCitations_.clear();
                assistantTrace_.clear();

                if (status != QProcess::NormalExit || exitCode != 0) {
                    assistantAbstained_ = true;
                    assistantAnswer_ = QStringLiteral("Assistant process error: %1")
                                           .arg(QString::fromUtf8(err.isEmpty() ? raw : err));
                } else {
                    const QJsonDocument doc = QJsonDocument::fromJson(raw);
                    if (doc.isObject()) {
                        const QJsonObject obj = doc.object();
                        assistantAnswer_ = obj.value("answer").toString();
                        assistantAbstained_ = obj.value("abstained").toBool();
                        for (const auto& c : obj.value("citations").toArray()) {
                            assistantCitations_.push_back(c.toString());
                        }
                        for (const auto& step : obj.value("tool_trace").toArray()) {
                            const QJsonObject so = step.toObject();
                            assistantTrace_.push_back(
                                QStringLiteral("%1 -> %2")
                                    .arg(so.value("tool").toString(),
                                         so.value("result").toString()));
                        }
                    } else {
                        assistantAbstained_ = false;
                        assistantAnswer_ = QString::fromUtf8(raw);
                    }
                }
                emit assistantChanged();
            });

    connect(&harnessProc_, &QProcess::finished, this,
            [this](int exitCode, QProcess::ExitStatus status) {
                harnessBusy_ = false;
                const QString out = QString::fromUtf8(harnessProc_.readAllStandardOutput()).trimmed();
                const QString err = QString::fromUtf8(harnessProc_.readAllStandardError()).trimmed();
                harnessPassed_ = (status == QProcess::NormalExit && exitCode == 0);
                harnessOutput_ = err.isEmpty() ? out : (out + "\n" + err);
                emit harnessChanged();
            });
}

void HmiBridge::tick() {
    bus_.value = input_;
    const bool wasSafe = controller_.isSafeMode();
    controller_.step();
    ++cycleCount_;

    const bool valid = input_.busOk && input_.speedKmh >= 0.0F && input_.speedKmh <= 300.0F;
    if (!valid) {
        validStreak_ = 0;
    } else if (wasSafe) {
        validStreak_ = std::min(validStreak_ + 1, HmiController::kRecoveryCount);
    } else {
        validStreak_ = 0;
    }

    displayOutput_ = display_.last;
    emit outputChanged();
}

void HmiBridge::setSpeedKmh(double v) {
    const float f = static_cast<float>(v);
    if (std::fabs(input_.speedKmh - f) < 1e-3F) return;
    input_.speedKmh = f;
    emit inputChanged();
}

QString HmiBridge::gear() const { return gearToString(input_.gear); }
void HmiBridge::setGear(const QString& g) {
    const Gear ng = stringToGear(g);
    if (input_.gear == ng) return;
    input_.gear = ng;
    emit inputChanged();
}

void HmiBridge::setWarningActive(bool v) {
    if (input_.warningActive == v) return;
    input_.warningActive = v;
    emit inputChanged();
}

void HmiBridge::setBusOk(bool v) {
    if (input_.busOk == v) return;
    input_.busOk = v;
    emit inputChanged();
}

QString HmiBridge::requestedScreen() const { return screenToString(input_.requestedScreen); }
void HmiBridge::setRequestedScreen(const QString& s) {
    const Screen ns = stringToScreen(s);
    if (input_.requestedScreen == ns) return;
    input_.requestedScreen = ns;
    emit inputChanged();
}

void HmiBridge::setRequestedTempC(double v) {
    const float f = static_cast<float>(v);
    if (std::fabs(input_.requestedTempC - f) < 1e-3F) return;
    input_.requestedTempC = f;
    emit inputChanged();
}

void HmiBridge::setRequestedVolume(int v) {
    if (input_.requestedVolume == v) return;
    input_.requestedVolume = v;
    emit inputChanged();
}

QString HmiBridge::requestedMode() const { return modeToString(input_.requestedMode); }
void HmiBridge::setRequestedMode(const QString& m) {
    const DriveMode nm = stringToMode(m);
    if (input_.requestedMode == nm) return;
    input_.requestedMode = nm;
    emit inputChanged();
}

QString HmiBridge::activeScreen() const { return screenToString(displayOutput_.activeScreen); }
QString HmiBridge::driveMode() const { return modeToString(displayOutput_.driveMode); }

QString HmiBridge::safetyStateText() const {
    switch (controller_.safetyState()) {
        case SafetyState::Normal: return QStringLiteral("NORMAL");
        case SafetyState::Warning: return QStringLiteral("WARNING");
        case SafetyState::SafeMode: return QStringLiteral("SAFE MODE");
    }
    return QStringLiteral("NORMAL");
}

QString HmiBridge::recoveryText() const {
    if (!controller_.isSafeMode()) return QString();
    return QStringLiteral("Recovery: %1 / %2 valid readings")
        .arg(validStreak_)
        .arg(HmiController::kRecoveryCount);
}

void HmiBridge::resetDefaults() {
    input_ = VehicleInput{};
    emit inputChanged();
}

QString HmiBridge::projectRoot() const {
#ifdef HMI_PROJECT_ROOT
    return QStringLiteral(HMI_PROJECT_ROOT);
#else
    return QCoreApplication::applicationDirPath();
#endif
}

QString HmiBridge::findPython() const {
    const QString root = projectRoot();
    const QStringList candidates = {
        QDir(root).filePath(".venv/Scripts/python.exe"),
        QDir(root).filePath(".venv/bin/python"),
        QDir(root + "/../fan_demo").filePath(".venv/Scripts/python.exe"),
        QDir(root + "/../fan_demo").filePath(".venv/bin/python"),
    };
    for (const auto& c : candidates) {
        if (QFileInfo::exists(c)) return c;
    }
    QString found = QStandardPaths::findExecutable("python3");
    if (found.isEmpty()) found = QStandardPaths::findExecutable("python");
    return found;
}

QString HmiBridge::findHarness() const {
    const QDir appDir(QCoreApplication::applicationDirPath());
    const QStringList candidates = {
        appDir.filePath("hmi_harness.exe"),
        appDir.filePath("hmi_harness"),
        QDir(projectRoot()).filePath("build/hmi_harness.exe"),
        QDir(projectRoot()).filePath("build/hmi_harness"),
    };
    for (const auto& c : candidates) {
        if (QFileInfo::exists(c)) return c;
    }
    return QString();
}

void HmiBridge::askAssistant(const QString& question) {
    if (assistantBusy_ || question.trimmed().isEmpty()) return;
    const QString python = findPython();
    if (python.isEmpty()) {
        assistantHasResponse_ = true;
        assistantAbstained_ = true;
        assistantCitations_.clear();
        assistantTrace_ = {QStringLiteral("python_lookup -> not_found")};
        assistantAnswer_ = QStringLiteral("Python interpreter not found. Create .venv in project root.");
        emit assistantChanged();
        return;
    }

    assistantBusy_ = true;
    emit assistantChanged();

    const QString root = projectRoot();
    QStringList args = {"-m", "agent.assistant", "--json"};
    const QString harness = findHarness();
    if (!harness.isEmpty()) {
        args << "--harness" << harness;
    }
    args << question.trimmed();

    assistantProc_.setWorkingDirectory(root);
    assistantProc_.start(python, args);
}

void HmiBridge::runScenarios() {
    if (harnessBusy_) return;
    const QString harness = findHarness();
    if (harness.isEmpty()) {
        harnessPassed_ = false;
        harnessOutput_ = QStringLiteral("hmi_harness binary not found. Build target hmi_harness first.");
        emit harnessChanged();
        return;
    }

    harnessBusy_ = true;
    harnessOutput_ = QStringLiteral("Running C++ SIL scenarios...");
    emit harnessChanged();

    harnessProc_.setWorkingDirectory(QCoreApplication::applicationDirPath());
    harnessProc_.start(harness, {QDir(projectRoot()).filePath("scenarios")});
}
