#pragma once

#include <QObject>
#include <QProcess>
#include <QString>
#include <QStringList>
#include <QTimer>

#include "hmi_controller.h"

class HmiBridge : public QObject {
    Q_OBJECT

    // Simulated vehicle / driver inputs
    Q_PROPERTY(double speedKmh READ speedKmh WRITE setSpeedKmh NOTIFY inputChanged)
    Q_PROPERTY(QString gear READ gear WRITE setGear NOTIFY inputChanged)
    Q_PROPERTY(bool warningActive READ warningActive WRITE setWarningActive NOTIFY inputChanged)
    Q_PROPERTY(bool busOk READ busOk WRITE setBusOk NOTIFY inputChanged)
    Q_PROPERTY(QString requestedScreen READ requestedScreen WRITE setRequestedScreen NOTIFY inputChanged)
    Q_PROPERTY(double requestedTempC READ requestedTempC WRITE setRequestedTempC NOTIFY inputChanged)
    Q_PROPERTY(int requestedVolume READ requestedVolume WRITE setRequestedVolume NOTIFY inputChanged)
    Q_PROPERTY(QString requestedMode READ requestedMode WRITE setRequestedMode NOTIFY inputChanged)

    // Deterministic outputs from HmiController
    Q_PROPERTY(QString activeScreen READ activeScreen NOTIFY outputChanged)
    Q_PROPERTY(double cabinTempC READ cabinTempC NOTIFY outputChanged)
    Q_PROPERTY(int volume READ volume NOTIFY outputChanged)
    Q_PROPERTY(QString driveMode READ driveMode NOTIFY outputChanged)
    Q_PROPERTY(bool warningBanner READ warningBanner NOTIFY outputChanged)
    Q_PROPERTY(bool safeMode READ safeMode NOTIFY outputChanged)
    Q_PROPERTY(QString safetyStateText READ safetyStateText NOTIFY outputChanged)
    Q_PROPERTY(bool screenBlocked READ screenBlocked NOTIFY outputChanged)
    Q_PROPERTY(bool modeOverridden READ modeOverridden NOTIFY outputChanged)
    Q_PROPERTY(bool volumeCapped READ volumeCapped NOTIFY outputChanged)
    Q_PROPERTY(QString recoveryText READ recoveryText NOTIFY outputChanged)
    Q_PROPERTY(int cycleCount READ cycleCount NOTIFY outputChanged)

    // Grounded RAG / AI assistant outputs
    Q_PROPERTY(bool assistantBusy READ assistantBusy NOTIFY assistantChanged)
    Q_PROPERTY(QString assistantAnswer READ assistantAnswer NOTIFY assistantChanged)
    Q_PROPERTY(QStringList assistantCitations READ assistantCitations NOTIFY assistantChanged)
    Q_PROPERTY(bool assistantAbstained READ assistantAbstained NOTIFY assistantChanged)
    Q_PROPERTY(bool assistantHasResponse READ assistantHasResponse NOTIFY assistantChanged)
    Q_PROPERTY(QStringList assistantTrace READ assistantTrace NOTIFY assistantChanged)

    // SIL harness output
    Q_PROPERTY(bool harnessBusy READ harnessBusy NOTIFY harnessChanged)
    Q_PROPERTY(QString harnessOutput READ harnessOutput NOTIFY harnessChanged)
    Q_PROPERTY(bool harnessPassed READ harnessPassed NOTIFY harnessChanged)

public:
    explicit HmiBridge(QObject* parent = nullptr);

    double speedKmh() const { return input_.speedKmh; }
    void setSpeedKmh(double v);

    QString gear() const;
    void setGear(const QString& g);

    bool warningActive() const { return input_.warningActive; }
    void setWarningActive(bool v);

    bool busOk() const { return input_.busOk; }
    void setBusOk(bool v);

    QString requestedScreen() const;
    void setRequestedScreen(const QString& s);

    double requestedTempC() const { return input_.requestedTempC; }
    void setRequestedTempC(double v);

    int requestedVolume() const { return input_.requestedVolume; }
    void setRequestedVolume(int v);

    QString requestedMode() const;
    void setRequestedMode(const QString& m);

    QString activeScreen() const;
    double cabinTempC() const { return displayOutput_.cabinTempC; }
    int volume() const { return displayOutput_.volume; }
    QString driveMode() const;
    bool warningBanner() const { return displayOutput_.warningBanner; }
    bool safeMode() const { return displayOutput_.safeMode; }
    QString safetyStateText() const;
    bool screenBlocked() const { return displayOutput_.activeScreen != input_.requestedScreen; }
    bool modeOverridden() const { return displayOutput_.driveMode != input_.requestedMode; }
    bool volumeCapped() const { return displayOutput_.volume < input_.requestedVolume; }
    QString recoveryText() const;
    int cycleCount() const { return cycleCount_; }

    bool assistantBusy() const { return assistantBusy_; }
    QString assistantAnswer() const { return assistantAnswer_; }
    QStringList assistantCitations() const { return assistantCitations_; }
    bool assistantAbstained() const { return assistantAbstained_; }
    bool assistantHasResponse() const { return assistantHasResponse_; }
    QStringList assistantTrace() const { return assistantTrace_; }

    bool harnessBusy() const { return harnessBusy_; }
    QString harnessOutput() const { return harnessOutput_; }
    bool harnessPassed() const { return harnessPassed_; }

    Q_INVOKABLE void askAssistant(const QString& question);
    Q_INVOKABLE void runScenarios();
    Q_INVOKABLE void resetDefaults();

signals:
    void inputChanged();
    void outputChanged();
    void assistantChanged();
    void harnessChanged();

private:
    struct BridgeBus : IVehicleBus {
        VehicleInput value{};
        VehicleInput read() override { return value; }
    };

    struct BridgeDisplay : IHmiDisplay {
        HmiOutput last{};
        void apply(const HmiOutput& o) override { last = o; }
    };

    void tick();
    QString findPython() const;
    QString findHarness() const;
    QString projectRoot() const;

    BridgeBus bus_;
    BridgeDisplay display_;
    HmiController controller_;
    VehicleInput input_{};
    HmiOutput displayOutput_{};
    QTimer timer_;
    int cycleCount_ = 0;
    int validStreak_ = 0;

    QProcess assistantProc_;
    bool assistantBusy_ = false;
    bool assistantHasResponse_ = false;
    bool assistantAbstained_ = false;
    QString assistantAnswer_;
    QStringList assistantCitations_;
    QStringList assistantTrace_;

    QProcess harnessProc_;
    bool harnessBusy_ = false;
    bool harnessPassed_ = false;
    QString harnessOutput_ = QStringLiteral("Click \"Run SIL Scenarios\" to grade all CSV tests with C++ hmi_harness.");
};
