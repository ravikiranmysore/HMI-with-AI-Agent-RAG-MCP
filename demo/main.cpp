#include <iostream>
#include <vector>

#include "hmi_controller.h"

namespace {

const char* screenName(Screen s) {
    switch (s) {
        case Screen::Home: return "Home";
        case Screen::Navigation: return "Navigation";
        case Screen::Climate: return "Climate";
        case Screen::Media: return "Media";
        case Screen::Settings: return "Settings";
        case Screen::Pairing: return "Pairing";
        case Screen::Video: return "Video";
    }
    return "Unknown";
}

const char* modeName(DriveMode m) {
    switch (m) {
        case DriveMode::Eco: return "Eco";
        case DriveMode::Normal: return "Normal";
        case DriveMode::Sport: return "Sport";
    }
    return "Unknown";
}

struct StubBus : IVehicleBus {
    VehicleInput current{};
    VehicleInput read() override { return current; }
};

struct ConsoleDisplay : IHmiDisplay {
    void apply(const HmiOutput& o) override {
        std::cout << "  screen=" << screenName(o.activeScreen)
                  << " temp=" << o.cabinTempC << "C"
                  << " vol=" << o.volume
                  << " mode=" << modeName(o.driveMode)
                  << " warn=" << o.warningBanner
                  << " safe=" << o.safeMode << '\n';
    }
};

}  // namespace

int main() {
    StubBus bus;
    ConsoleDisplay display;
    HmiController controller(bus, display);

    const std::vector<VehicleInput> trace = {
        {0.0F, Gear::Park, false, true, Screen::Video, 21.0F, 40, DriveMode::Normal},
        {0.0F, Gear::Drive, false, true, Screen::Video, 21.0F, 40, DriveMode::Sport},
        {60.0F, Gear::Drive, false, true, Screen::Settings, 14.0F, 85, DriveMode::Sport},
        {60.0F, Gear::Drive, true, true, Screen::Navigation, 22.0F, 85, DriveMode::Sport},
        {60.0F, Gear::Drive, false, false, Screen::Pairing, 22.0F, 90, DriveMode::Sport},
    };

    for (std::size_t i = 0; i < trace.size(); ++i) {
        std::cout << "t=" << i * 100 << "ms\n";
        bus.current = trace[i];
        controller.step();
    }
    return 0;
}
