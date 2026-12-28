#include "test_harness.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

#include "wuhu/input/quest_mapping.h"
#include "wuhu/input/wiimote_report.h"
#include "wuhu/input/wiimote_state.h"
#include "wuhu/net/codec.h"
#include "wuhu/vr/comfort.h"

namespace {

using wuhu::input::ComputePairingPin;
using wuhu::input::ControllerMode;
using wuhu::input::HandSample;
using wuhu::input::kDpadLeft;
using wuhu::input::kDpadUp;
using wuhu::input::kInputFlagRecenter;
using wuhu::input::kNunchukButtonC;
using wuhu::input::kNunchukButtonZ;
using wuhu::input::kWiiButtonA;
using wuhu::input::kWiiButtonB;
using wuhu::input::kWiiButtonDown;
using wuhu::input::kWiiButtonHome;
using wuhu::input::kWiiButtonLeft;
using wuhu::input::kWiiButtonMinus;
using wuhu::input::kWiiButtonOne;
using wuhu::input::kWiiButtonPlus;
using wuhu::input::kWiiButtonRight;
using wuhu::input::kWiiButtonTwo;
using wuhu::input::kWiiButtonUp;
using wuhu::input::MakeDataReportingReport;
using wuhu::input::MakeLedRumbleReport;
using wuhu::input::MapQuestControllers;
using wuhu::input::MappingSettings;
using wuhu::input::ParseWiimoteReport;
using wuhu::input::WiiInputFrame;

void TestInputFrameRoundTrip() {
    WiiInputFrame frame;
    frame.sequence = 0xDEADBEEFu;
    frame.timestamp_us = 0x0123456789ABCDEFull;
    frame.buttons = kWiiButtonA | kWiiButtonPlus | kWiiButtonLeft;
    frame.extension_buttons = kNunchukButtonC | kNunchukButtonZ;
    frame.accel = {0, 512, 1023};
    frame.gyro = {-32767, 0, 12345};
    frame.pointer_valid = 1;
    frame.flags = kInputFlagRecenter;
    frame.pointer_x = 1023;
    frame.pointer_y = 767;
    frame.nunchuk_present = 1;
    frame.nunchuk_stick_x = 255;
    frame.nunchuk_stick_y = 0;
    frame.motion_plus_present = 1;
    frame.nunchuk_accel = {10, 512, 1000};

    CHECK(IsValidInputFrame(frame));
    const auto wire = SerializeInputFrame(frame);
    CHECK(wire.size() == 48);

    WiiInputFrame decoded;
    CHECK(wuhu::input::DeserializeInputFrame(wire, decoded));
    CHECK(decoded == frame);
    CHECK(wuhu::input::InputFrameChecksum(frame) != 0);

    auto corrupt_body = wire;
    corrupt_body[20] = static_cast<uint8_t>(corrupt_body[20] ^ 0x01u);
    WiiInputFrame rejected;
    CHECK(!wuhu::input::DeserializeInputFrame(corrupt_body, rejected));

    auto corrupt_checksum = wire;
    corrupt_checksum[47] = static_cast<uint8_t>(corrupt_checksum[47] ^ 0xFFu);
    CHECK(!wuhu::input::DeserializeInputFrame(corrupt_checksum, rejected));

    WiiInputFrame invalid = frame;
    invalid.buttons = 1u << 11;
    CHECK(!IsValidInputFrame(invalid));

    invalid = frame;
    invalid.extension_buttons = 1u << 2;
    CHECK(!IsValidInputFrame(invalid));

    invalid = frame;
    invalid.accel[0] = 1024;
    CHECK(!IsValidInputFrame(invalid));

    invalid = frame;
    invalid.nunchuk_accel[2] = 1024;
    CHECK(!IsValidInputFrame(invalid));

    invalid = frame;
    invalid.pointer_y = 768;
    CHECK(!IsValidInputFrame(invalid));

    invalid = frame;
    invalid.pointer_valid = 2;
    CHECK(!IsValidInputFrame(invalid));

    invalid = frame;
    invalid.flags = 0x02;
    CHECK(!IsValidInputFrame(invalid));
}

void TestWiimoteReportParsing() {
    auto buttons_for = [](uint8_t byte0, uint8_t byte1) {
        const std::array<uint8_t, 3> report{0x30, byte0, byte1};
        WiiInputFrame frame;
        frame.buttons = 0xFFFFu;
        const auto result = ParseWiimoteReport(report.data(), report.size(), frame);
        CHECK(result.ok);
        CHECK(!result.has_accel);
        CHECK(!result.has_extension);
        CHECK(result.report_id == 0x30);
        return frame.buttons;
    };

    CHECK(buttons_for(0x00, 0x08) == kWiiButtonA);
    CHECK(buttons_for(0x00, 0x04) == kWiiButtonB);
    CHECK(buttons_for(0x00, 0x02) == kWiiButtonOne);
    CHECK(buttons_for(0x00, 0x01) == kWiiButtonTwo);
    CHECK(buttons_for(0x00, 0x10) == kWiiButtonMinus);
    CHECK(buttons_for(0x00, 0x80) == kWiiButtonHome);
    CHECK(buttons_for(0x10, 0x00) == kWiiButtonPlus);
    CHECK(buttons_for(0x08, 0x00) == kWiiButtonUp);
    CHECK(buttons_for(0x04, 0x00) == kWiiButtonDown);
    CHECK(buttons_for(0x02, 0x00) == kWiiButtonRight);
    CHECK(buttons_for(0x01, 0x00) == kWiiButtonLeft);
    CHECK(buttons_for(0xFF, 0xFF) ==
          (kWiiButtonLeft | kWiiButtonRight | kWiiButtonDown | kWiiButtonUp | kWiiButtonPlus |
           kWiiButtonTwo | kWiiButtonOne | kWiiButtonB | kWiiButtonA | kWiiButtonMinus |
           kWiiButtonHome));

    const std::array<uint8_t, 6> accel_report{0x31, 0x00, 0x08, 0x40, 0x80, 0xC0};
    WiiInputFrame frame;
    const auto result = ParseWiimoteReport(accel_report.data(), accel_report.size(), frame);
    CHECK(result.ok);
    CHECK(result.has_accel);
    CHECK(!result.has_extension);
    CHECK(frame.buttons == kWiiButtonA);
    CHECK(frame.accel[0] == 256);
    CHECK(frame.accel[1] == 512);
    CHECK(frame.accel[2] == 768);

    const std::array<uint8_t, 6> extension_report{0x35, 0x00, 0x00, 0x80, 0x80, 0x80};
    const auto ext = ParseWiimoteReport(extension_report.data(), extension_report.size(), frame);
    CHECK(ext.ok);
    CHECK(ext.has_accel);
    CHECK(ext.has_extension);

    const std::array<uint8_t, 5> short_accel{0x31, 0x00, 0x00, 0x80, 0x80};
    CHECK(!ParseWiimoteReport(short_accel.data(), short_accel.size(), frame).ok);

    const std::array<uint8_t, 4> status{0x20, 0x00, 0x00, 0x00};
    CHECK(!ParseWiimoteReport(status.data(), status.size(), frame).ok);
    CHECK(!ParseWiimoteReport(nullptr, 0, frame).ok);
}

void TestWiimoteHelpers() {
    const auto led_on = MakeLedRumbleReport(0x05, true);
    CHECK(led_on[0] == 0x11);
    CHECK(led_on[1] == 0x51);

    const auto led_off = MakeLedRumbleReport(0x0A, false);
    CHECK(led_off[0] == 0x11);
    CHECK(led_off[1] == 0xA0);

    const auto continuous = MakeDataReportingReport(true, 0x35);
    CHECK(continuous[0] == 0x12);
    CHECK(continuous[1] == 0x04);
    CHECK(continuous[2] == 0x35);

    const auto on_change = MakeDataReportingReport(false, 0x31);
    CHECK(on_change[1] == 0x00);
    CHECK(on_change[2] == 0x31);

    const std::array<uint8_t, 6> host{0x11, 0x22, 0x33, 0x44, 0x55, 0x66};
    const std::array<uint8_t, 6> remote{0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6};
    const std::array<uint8_t, 6> sync_pin{0x66, 0x55, 0x44, 0x33, 0x22, 0x11};
    const std::array<uint8_t, 6> temporary_pin{0xA6, 0xA5, 0xA4, 0xA3, 0xA2, 0xA1};
    CHECK(ComputePairingPin(true, host, remote) == sync_pin);
    CHECK(ComputePairingPin(false, host, remote) == temporary_pin);
}

void TestQuestMapping() {
    HandSample right;
    right.active = true;
    right.primary = true;
    right.trigger = 0.5f;
    right.menu = true;
    right.dpad = kDpadUp | kDpadLeft;
    right.pointer_valid = true;
    right.pointer_uv = {0.0f, 1.0f};
    right.proper_accel_g = {0.0f, 0.0f, 1.0f};
    right.angular_velocity_rad_s = {1.0f, 0.0f, -1.0f};
    right.recenter = true;

    HandSample left;
    left.active = true;
    left.trigger = 0.6f;
    left.grip = 0.7f;
    left.stick_x = 1.0f;
    left.stick_y = -1.0f;
    left.proper_accel_g = {1.0f, 0.0f, 0.0f};

    const MappingSettings single{ControllerMode::SingleWiimote, false};
    const auto one = MapQuestControllers(right, left, single, 42, 123456);
    CHECK(one.sequence == 42);
    CHECK(one.timestamp_us == 123456);
    CHECK(one.buttons == (kWiiButtonA | kWiiButtonB | kWiiButtonPlus | kWiiButtonUp | kWiiButtonLeft));
    CHECK(one.pointer_valid == 1);
    CHECK(one.pointer_x == 512);
    CHECK(one.pointer_y == 0);
    CHECK(one.accel[0] == 512);
    CHECK(one.accel[1] == 512);
    CHECK(one.accel[2] == 672);
    CHECK(one.gyro[0] == 440);
    CHECK(one.gyro[1] == 0);
    CHECK(one.gyro[2] == -440);
    CHECK(one.nunchuk_present == 0);
    CHECK(one.motion_plus_present == 1);
    CHECK((one.flags & kInputFlagRecenter) != 0);
    CHECK(IsValidInputFrame(one));

    const MappingSettings split{ControllerMode::WiimoteAndNunchuk, false};
    const auto two = MapQuestControllers(right, left, split, 1, 2);
    CHECK(two.nunchuk_present == 1);
    CHECK(two.extension_buttons == (kNunchukButtonC | kNunchukButtonZ));
    CHECK(two.nunchuk_stick_x == 255);
    CHECK(two.nunchuk_stick_y == 1);
    CHECK(two.nunchuk_accel[0] == 672);
    CHECK(two.nunchuk_accel[1] == 512);
    CHECK(IsValidInputFrame(two));

    left.primary = true;
    left.pointer_valid = true;
    left.pointer_uv = {-1.0f, 0.0f};
    const MappingSettings left_handed{ControllerMode::WiimoteAndNunchuk, true};
    const auto swapped = MapQuestControllers(right, left, left_handed, 3, 4);
    CHECK((swapped.buttons & kWiiButtonA) != 0);
    CHECK(swapped.pointer_valid == 1);
    CHECK(swapped.pointer_x == 0);
    CHECK(swapped.pointer_y == 384);
    CHECK(swapped.nunchuk_present == 1);
    CHECK(swapped.nunchuk_stick_x == 128);
    CHECK(IsValidInputFrame(swapped));

    right.proper_accel_g = {10.0f, -10.0f, 0.0f};
    const auto clamped = MapQuestControllers(right, left, single, 5, 6);
    CHECK(clamped.accel[0] == 1023);
    CHECK(clamped.accel[1] == 0);
    CHECK(clamped.accel[2] == 512);

    const HandSample inactive;
    const auto idle = MapQuestControllers(inactive, inactive, single, 7, 8);
    CHECK(idle.sequence == 7);
    CHECK(idle.timestamp_us == 8);
    CHECK(idle.buttons == 0);
    CHECK(idle.accel[0] == 512);
    CHECK(idle.nunchuk_present == 0);
    CHECK(idle.pointer_valid == 0);
    CHECK(idle.motion_plus_present == 0);
}

void TestSnapTurn() {
    wuhu::vr::ComfortSettings settings;
    wuhu::vr::SnapTurn turn;

    CHECK_NEAR(turn.Update(0.64f, settings), 0.0f, 1e-6);
    CHECK_NEAR(turn.Update(0.65f, settings), settings.snap_turn_radians, 1e-6);
    CHECK_NEAR(turn.Update(0.80f, settings), 0.0f, 1e-6);
    CHECK_NEAR(turn.Update(0.31f, settings), 0.0f, 1e-6);
    CHECK_NEAR(turn.Update(0.30f, settings), 0.0f, 1e-6);
    CHECK_NEAR(turn.Update(0.50f, settings), 0.0f, 1e-6);
    CHECK_NEAR(turn.Update(-0.80f, settings), -settings.snap_turn_radians, 1e-6);
    CHECK_NEAR(turn.Update(-0.80f, settings), 0.0f, 1e-6);

    turn.Reset();
    CHECK_NEAR(turn.Update(0.80f, settings), settings.snap_turn_radians, 1e-6);
}

void TestRoomCodes() {
    using namespace wuhu::net;
    CHECK(kProtocolVersion == 1);
    CHECK(EncodeRoomCode(0) == "AAAAAA");
    CHECK(EncodeRoomCode(31) == "9AAAAA");

    uint32_t value = 0;
    CHECK(DecodeRoomCode("AAAAAA", value));
    CHECK(value == 0);
    CHECK(DecodeRoomCode("9AAAAA", value));
    CHECK(value == 31);

    const std::array<uint32_t, 6> samples{0u, 1u, 31u, 32u, 0x12345678u, 0x3FFFFFFFu};
    for (const uint32_t sample : samples) {
        const std::string code = EncodeRoomCode(sample);
        CHECK(code.size() == 6);
        uint32_t decoded = 0;
        CHECK(DecodeRoomCode(code, decoded));
        CHECK(decoded == (sample & 0x3FFFFFFFu));
    }

    CHECK(!DecodeRoomCode("AAAAA", value));
    CHECK(!DecodeRoomCode("AAAAAAA", value));
    CHECK(!DecodeRoomCode("", value));
    CHECK(!DecodeRoomCode("aaaaaa", value));
    CHECK(!DecodeRoomCode("ABCDE0", value));
    CHECK(!DecodeRoomCode("ABCDEO", value));
    CHECK(!DecodeRoomCode("ABCDEI", value));
    CHECK(!DecodeRoomCode("ABCDE1", value));
}

}  // namespace

void RunAllCoreTests() {
    TestInputFrameRoundTrip();
    TestWiimoteReportParsing();
    TestWiimoteHelpers();
    TestQuestMapping();
    TestSnapTurn();
    TestRoomCodes();
}
