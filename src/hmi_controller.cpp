#include "hmi_controller.h"

#include <algorithm>
#include <cmath>

HmiController::HmiController(IVehicleBus& bus, IHmiDisplay& display)
    : bus_(bus), display_(display) {
    // REQ-09: deterministic startup state before first step().
    output_ = HmiOutput{};
    display_.apply(output_);
}

bool HmiController::isValid(const VehicleInput& input) {
    // REQ-07: NaN fails both comparisons, so it is treated as invalid.
    return input.busOk && input.speedKmh >= kMinValidSpeedKmh &&
           input.speedKmh <= kMaxValidSpeedKmh;
}

float HmiController::clampTemp(float requested, float fallback) {
    if (std::isnan(requested)) return fallback;
    return std::clamp(requested, kMinTempC, kMaxTempC);
}

int HmiController::clampVolume(int requested, bool alertActive) {
    const int upper = alertActive ? kAlertVolumeCap : kMaxVolume;
    return std::clamp(requested, kMinVolume, upper);
}

Screen HmiController::resolveScreen(Screen requested, Gear gear, float speedKmh, bool safeMode) {
    const bool distracting =
        requested == Screen::Video || requested == Screen::Settings || requested == Screen::Pairing;
    if (safeMode && distracting) return Screen::Home;
    if (speedKmh > kLockoutSpeedKmh && distracting) return Screen::Home;  // REQ-02
    if (gear != Gear::Park && requested == Screen::Video) return Screen::Home;  // REQ-03
    return requested;
}

DriveMode HmiController::resolveMode(DriveMode requested, bool alertActive) {
    if (alertActive && requested == DriveMode::Sport) return DriveMode::Normal;  // REQ-06
    return requested;
}

void HmiController::step() {
    const VehicleInput input = bus_.read();

    if (!isValid(input)) {
        state_ = SafetyState::SafeMode;  // REQ-07
        validCount_ = 0;
    } else if (state_ == SafetyState::SafeMode) {
        if (++validCount_ >= kRecoveryCount) {  // REQ-08
            state_ = input.warningActive ? SafetyState::Warning : SafetyState::Normal;
        }
    } else {
        state_ = input.warningActive ? SafetyState::Warning : SafetyState::Normal;
    }

    const bool safeMode = (state_ == SafetyState::SafeMode);
    const bool alertActive = (state_ != SafetyState::Normal);

    output_.cabinTempC = clampTemp(input.requestedTempC, output_.cabinTempC);  // REQ-04
    output_.volume = clampVolume(input.requestedVolume, alertActive);          // REQ-05
    output_.driveMode = resolveMode(input.requestedMode, alertActive);         // REQ-06
    output_.activeScreen =
        resolveScreen(input.requestedScreen, input.gear, input.speedKmh, safeMode);
    output_.warningBanner = alertActive;
    output_.safeMode = safeMode;

    display_.apply(output_);
}
