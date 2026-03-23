#pragma once
#include <cstdint>

namespace G29 {
    // USB IDs
    constexpr uint16_t VENDOR_ID = 0x046d;
    constexpr uint16_t PRODUCT_ID_PS3 = 0xc24f;
    constexpr uint16_t PRODUCT_ID_PS4 = 0xc260;

    // HID report byte offsets
    constexpr int STEERING_LO = 0;
    constexpr int STEERING_HI = 1;
    constexpr int GAS_PEDAL = 2;
    constexpr int BRAKE_PEDAL = 3;
    constexpr int CLUTCH_PEDAL = 4;
    constexpr int BUTTONS_1 = 5;
    constexpr int BUTTONS_2 = 6;
    constexpr int BUTTONS_3 = 7;

    // Button masks (byte 1)
    constexpr uint8_t BTN_X = 0x01;
    constexpr uint8_t BTN_SQUARE = 0x02;
    constexpr uint8_t BTN_CIRCLE = 0x04;
    constexpr uint8_t BTN_TRIANGLE = 0x08;
    constexpr uint8_t BTN_R2 = 0x10;
    constexpr uint8_t BTN_L2 = 0x20;

    // Buttons byte 2
    constexpr uint8_t BTN_SHARE = 0x01;
    constexpr uint8_t BTN_OPTIONS = 0x02;
    constexpr uint8_t BTN_PS = 0x04;
    constexpr uint8_t BTN_R_PADDLE = 0x08;
    constexpr uint8_t BTN_L_PADDLE = 0x10;

    // D-pad (byte 3, lower nibble)
    constexpr uint8_t DPAD_UP = 0x00;
    constexpr uint8_t DPAD_DOWN = 0x04;
    constexpr uint8_t DPAD_LEFT = 0x06;
    constexpr uint8_t DPAD_RIGHT = 0x02;
    constexpr uint8_t DPAD_NONE = 0x08;
}
