#pragma once

#include "interfaces.h"

enum class SafetyState { Normal, Warning, SafeMode };

class HmiController {
public:
    static constexpr float kLockoutSpeedKmh = 5.0F;
    static constexpr float kMinValidSpeedKmh = 0.0F;
    static constexpr float kMaxValidSpeedKmh = 300.0F;
    static constexpr float kMinTempC = 16.0F;
    static constexpr float kMaxTempC = 30.0F;
    static constexpr int kMinVolume = 0;
    static constexpr int kMaxVolume = 100;
    static constexpr int kAlertVolumeCap = 60;
    static constexpr int kRecoveryCount = 3;

    HmiController(IVehicleBus& bus, IHmiDisplay& display);

    // Call once every 100 ms of simulated time (REQ-01).
    void step();

    SafetyState safetyState() const { return state_; }
    const HmiOutput& output() const { return output_; }
    bool isSafeMode() const { return state_ == SafetyState::SafeMode; }

private:
    static bool isValid(const VehicleInput& input);
    static float clampTemp(float requested, float fallback);
    static int clampVolume(int requested, bool alertActive);
    static Screen resolveScreen(Screen requested, Gear gear, float speedKmh, bool safeMode);
    static DriveMode resolveMode(DriveMode requested, bool alertActive);

    IVehicleBus& bus_;
    IHmiDisplay& display_;
    SafetyState state_ = SafetyState::Normal;
    HmiOutput output_{};
    int validCount_ = 0;
};
