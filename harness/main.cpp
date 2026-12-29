// Runs every CSV scenario against HmiController and writes report.html (REQ-11).
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "hmi_controller.h"

namespace fs = std::filesystem;

namespace {

struct FakeBus : IVehicleBus {
    VehicleInput value{};
    VehicleInput read() override { return value; }
};

struct FakeDisplay : IHmiDisplay {
    HmiOutput last{};
    void apply(const HmiOutput& o) override { last = o; }
};

bool parseGear(const std::string& s, Gear& out) {
    if (s == "P" || s == "Park") { out = Gear::Park; return true; }
    if (s == "R" || s == "Reverse") { out = Gear::Reverse; return true; }
    if (s == "N" || s == "Neutral") { out = Gear::Neutral; return true; }
    if (s == "D" || s == "Drive") { out = Gear::Drive; return true; }
    return false;
}

bool parseScreen(const std::string& s, Screen& out) {
    if (s == "Home") { out = Screen::Home; return true; }
    if (s == "Navigation") { out = Screen::Navigation; return true; }
    if (s == "Climate") { out = Screen::Climate; return true; }
    if (s == "Media") { out = Screen::Media; return true; }
    if (s == "Settings") { out = Screen::Settings; return true; }
    if (s == "Pairing") { out = Screen::Pairing; return true; }
    if (s == "Video") { out = Screen::Video; return true; }
    return false;
}

bool parseMode(const std::string& s, DriveMode& out) {
    if (s == "Eco") { out = DriveMode::Eco; return true; }
    if (s == "Normal") { out = DriveMode::Normal; return true; }
    if (s == "Sport") { out = DriveMode::Sport; return true; }
    return false;
}

std::string runScenario(const fs::path& file) {
    std::ifstream in(file);
    std::string line;
    if (!std::getline(in, line)) return "file is empty or unreadable";

    FakeBus bus;
    FakeDisplay display;
    HmiController controller(bus, display);
    int row = 1;
    int steps = 0;

    while (std::getline(in, line)) {
        ++row;
        if (line.empty() || line == "\r") continue;
        std::replace(line.begin(), line.end(), ',', ' ');
        std::istringstream fields(line);

        long timeMs = 0;
        float speed = 0.0F, reqTemp = 0.0F, expTemp = 0.0F;
        int warning = 0, busOk = 0, reqVol = 0, expVol = 0, expWarn = 0, expSafe = 0;
        std::string gearStr, reqScreenStr, reqModeStr, expScreenStr, expModeStr, extra;

        if (!(fields >> timeMs >> speed >> gearStr >> warning >> busOk >> reqScreenStr >>
              reqTemp >> reqVol >> reqModeStr >> expScreenStr >> expTemp >> expVol >>
              expModeStr >> expWarn >> expSafe) ||
            (fields >> extra)) {
            return "bad data in row " + std::to_string(row);
        }

        Gear gear{};
        Screen reqScreen{}, expScreen{};
        DriveMode reqMode{}, expMode{};
        if (!parseGear(gearStr, gear) || !parseScreen(reqScreenStr, reqScreen) ||
            !parseMode(reqModeStr, reqMode) || !parseScreen(expScreenStr, expScreen) ||
            !parseMode(expModeStr, expMode)) {
            return "invalid enum value in row " + std::to_string(row);
        }
        if (timeMs != steps * 100L) {
            return "time is not in 100 ms steps, row " + std::to_string(row);
        }

        bus.value = {speed, gear, warning != 0, busOk != 0, reqScreen, reqTemp, reqVol, reqMode};
        controller.step();
        ++steps;

        const HmiOutput& o = display.last;
        if (o.activeScreen != expScreen) return "wrong screen in row " + std::to_string(row);
        if (std::fabs(o.cabinTempC - expTemp) > 1e-3F) {
            return "wrong temp in row " + std::to_string(row);
        }
        if (o.volume != expVol) return "wrong volume in row " + std::to_string(row);
        if (o.driveMode != expMode) return "wrong drive mode in row " + std::to_string(row);
        if (o.warningBanner != (expWarn != 0)) {
            return "wrong warning banner in row " + std::to_string(row);
        }
        if (o.safeMode != (expSafe != 0)) {
            return "wrong safeMode flag in row " + std::to_string(row);
        }
    }
    return steps > 0 ? "" : "no data rows";
}

}  // namespace

int main(int argc, char** argv) {
    const fs::path dir = argc > 1 ? fs::path(argv[1]) : fs::path(SCENARIO_DIR);
    std::vector<fs::path> files;
    std::error_code error;
    for (const auto& entry : fs::directory_iterator(dir, error)) {
        if (entry.path().extension() == ".csv") files.push_back(entry.path());
    }
    if (files.empty()) {
        std::cerr << "No scenarios found\n";
        return 1;
    }
    std::sort(files.begin(), files.end());

    std::ofstream report("report.html");
    report << "<!doctype html><meta charset=\"utf-8\"><title>HMI Report</title>\n"
              "<h1>HMI Scenario Report</h1>\n<table border=\"1\" cellpadding=\"6\">\n"
              "<tr><th>Scenario</th><th>Result</th><th>Details</th></tr>\n";
    int failed = 0;
    for (const auto& file : files) {
        const std::string problem = runScenario(file);
        const char* result = problem.empty() ? "PASS" : "FAIL";
        if (!problem.empty()) ++failed;
        const std::string name = file.filename().string();
        std::cout << result << "  " << name << "  " << problem << '\n';
        report << "<tr><td>" << name << "</td><td>" << result << "</td><td>"
               << problem << "</td></tr>\n";
    }
    report << "</table>\n";
    std::cout << files.size() - failed << " of " << files.size() << " passed\n";
    return failed == 0 ? 0 : 1;
}
