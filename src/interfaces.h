#pragma once

enum class Gear { Park, Reverse, Neutral, Drive };

enum class Screen { Home, Navigation, Climate, Media, Settings, Pairing, Video };

enum class DriveMode { Eco, Normal, Sport };

struct VehicleInput {
    float speedKmh = 0.0F;
    Gear gear = Gear::Park;
    bool warningActive = false;
    bool busOk = true;
    Screen requestedScreen = Screen::Home;
    float requestedTempC = 22.0F;
    int requestedVolume = 30;
    DriveMode requestedMode = DriveMode::Normal;
};

struct HmiOutput {
    Screen activeScreen = Screen::Home;
    float cabinTempC = 22.0F;
    int volume = 30;
    DriveMode driveMode = DriveMode::Normal;
    bool warningBanner = false;
    bool safeMode = false;
};

class IVehicleBus {
public:
    virtual ~IVehicleBus() = default;
    virtual VehicleInput read() = 0;
};

class IHmiDisplay {
public:
    virtual ~IHmiDisplay() = default;
    virtual void apply(const HmiOutput& output) = 0;
};
