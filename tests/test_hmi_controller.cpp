#ifdef USE_MINI_GTEST
#include "mini_gtest.h"
#else
#include <gtest/gtest.h>
#endif

#include <limits>

#include "hmi_controller.h"

namespace {

struct FakeBus : IVehicleBus {
    VehicleInput value{};
    VehicleInput read() override { return value; }
};

struct FakeDisplay : IHmiDisplay {
    HmiOutput last{Screen::Video, 99.0F, 99, DriveMode::Sport, true, true};
    void apply(const HmiOutput& o) override { last = o; }
};

class HmiControllerTest : public ::testing::Test {
protected:
    FakeBus bus;
    FakeDisplay display;
    HmiController controller{bus, display};

    void stepWith(const VehicleInput& in) {
        bus.value = in;
        controller.step();
    }
};

TEST_F(HmiControllerTest, REQ09_SafeStartupState) {
    EXPECT_EQ(display.last.activeScreen, Screen::Home);
    EXPECT_FLOAT_EQ(display.last.cabinTempC, 22.0F);
    EXPECT_EQ(display.last.volume, 30);
    EXPECT_EQ(display.last.driveMode, DriveMode::Normal);
    EXPECT_FALSE(display.last.warningBanner);
    EXPECT_FALSE(display.last.safeMode);
}

TEST_F(HmiControllerTest, REQ02_BlocksDistractingScreensAbove5Kmh) {
    for (Screen s : {Screen::Video, Screen::Settings, Screen::Pairing}) {
        VehicleInput in{};
        in.speedKmh = 5.1F;
        in.gear = Gear::Drive;
        in.requestedScreen = s;
        stepWith(in);
        EXPECT_EQ(display.last.activeScreen, Screen::Home);
    }

    VehicleInput nav{};
    nav.speedKmh = 100.0F;
    nav.gear = Gear::Drive;
    nav.requestedScreen = Screen::Navigation;
    stepWith(nav);
    EXPECT_EQ(display.last.activeScreen, Screen::Navigation);
}

TEST_F(HmiControllerTest, REQ03_BlocksVideoWhenNotInParkEvenAtZeroSpeed) {
    for (Gear g : {Gear::Reverse, Gear::Neutral, Gear::Drive}) {
        VehicleInput in{};
        in.speedKmh = 0.0F;
        in.gear = g;
        in.requestedScreen = Screen::Video;
        stepWith(in);
        EXPECT_EQ(display.last.activeScreen, Screen::Home);
    }
}

TEST_F(HmiControllerTest, REQ04_ClampsCabinTemperature) {
    VehicleInput low{};
    low.requestedTempC = 12.0F;
    stepWith(low);
    EXPECT_FLOAT_EQ(display.last.cabinTempC, 16.0F);

    VehicleInput high{};
    high.requestedTempC = 36.0F;
    stepWith(high);
    EXPECT_FLOAT_EQ(display.last.cabinTempC, 30.0F);

    VehicleInput nanTemp{};
    nanTemp.requestedTempC = std::numeric_limits<float>::quiet_NaN();
    stepWith(nanTemp);
    EXPECT_FLOAT_EQ(display.last.cabinTempC, 30.0F);
}

TEST_F(HmiControllerTest, REQ05_REQ06_WarningCapsVolumeAndOverridesSport) {
    VehicleInput in{};
    in.warningActive = true;
    in.requestedVolume = 95;
    in.requestedMode = DriveMode::Sport;
    stepWith(in);

    EXPECT_TRUE(display.last.warningBanner);
    EXPECT_FALSE(display.last.safeMode);
    EXPECT_EQ(display.last.volume, 60);
    EXPECT_EQ(display.last.driveMode, DriveMode::Normal);
}

TEST_F(HmiControllerTest, REQ07_InvalidBusReadingEntersSafeMode) {
    const float nan = std::numeric_limits<float>::quiet_NaN();
    for (float speed : {-0.1F, 300.1F, nan}) {
        FakeBus freshBus;
        FakeDisplay freshDisplay;
        HmiController fresh{freshBus, freshDisplay};
        freshBus.value = {speed, Gear::Drive, false, true, Screen::Settings, 22.0F, 90, DriveMode::Sport};
        fresh.step();
        EXPECT_TRUE(fresh.isSafeMode());
        EXPECT_EQ(freshDisplay.last.activeScreen, Screen::Home);
        EXPECT_EQ(freshDisplay.last.volume, 60);
        EXPECT_EQ(freshDisplay.last.driveMode, DriveMode::Normal);
    }

    VehicleInput busErr{};
    busErr.busOk = false;
    stepWith(busErr);
    EXPECT_TRUE(controller.isSafeMode());
}

TEST_F(HmiControllerTest, REQ08_SafeModeClearsAfterThreeConsecutiveValidReadings) {
    VehicleInput bad{};
    bad.busOk = false;
    stepWith(bad);
    EXPECT_TRUE(controller.isSafeMode());

    VehicleInput ok{};
    ok.speedKmh = 30.0F;
    ok.gear = Gear::Drive;
    stepWith(ok);
    stepWith(ok);
    EXPECT_TRUE(controller.isSafeMode());

    // Interrupt with invalid speed -> must restart count.
    stepWith(bad);
    stepWith(ok);
    stepWith(ok);
    EXPECT_TRUE(controller.isSafeMode());

    stepWith(ok);
    EXPECT_FALSE(controller.isSafeMode());
}

}  // namespace
