#include "g29_driver.h"
#include "g29_mappings.h"
#include "util/state.h"

#include <hidapi/hidapi.h>
#include <cstring>
#include <algorithm>
#include <chrono>

// ------------------------------------------------------------------ lifecycle

G29Driver::~G29Driver() {
    stopPolling();
    disconnect();
}

bool G29Driver::connect() {
    if (device_) return true;

    // Try PS3 mode first, then PS4
    device_ = hid_open(G29::VENDOR_ID, G29::PRODUCT_ID_PS3, nullptr);
    if (!device_) {
        device_ = hid_open(G29::VENDOR_ID, G29::PRODUCT_ID_PS4, nullptr);
    }

    if (device_) {
        hid_set_nonblocking(device_, 1);
    }
    return device_ != nullptr;
}

void G29Driver::disconnect() {
    stopPolling();
    if (device_) {
        hid_close(device_);
        device_ = nullptr;
    }
}

// ------------------------------------------------------------------- polling

void G29Driver::startPolling(SimState& state) {
    if (running_.load()) return;
    running_.store(true);
    poll_thread_ = std::thread(&G29Driver::pollLoop, this, std::ref(state));
}

void G29Driver::stopPolling() {
    running_.store(false);
    if (poll_thread_.joinable()) {
        poll_thread_.join();
    }
}

void G29Driver::pollLoop(SimState& state) {
    uint8_t buf[64];
    while (running_.load()) {
        int bytes = hid_read(device_, buf, sizeof(buf));
        if (bytes > 0) {
            parseReport(buf, bytes, state);
        }
        // ~100 Hz
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

// ------------------------------------------------------------ report parsing

void G29Driver::parseReport(const uint8_t* data, int length, SimState& state) {
    if (length < 8) return;

    // Steering: 16-bit little-endian, centered at ~0x7FFF
    uint16_t steer_raw = static_cast<uint16_t>(data[G29::STEERING_LO])
                       | (static_cast<uint16_t>(data[G29::STEERING_HI]) << 8);
    float steer_norm = (static_cast<float>(steer_raw) / 65535.0f) * 2.0f - 1.0f;
    state.steering_angle.store(std::clamp(steer_norm, -1.0f, 1.0f));

    // Pedals: 0xFF = released, 0x00 = fully pressed (inverted)
    float gas   = 1.0f - (static_cast<float>(data[G29::GAS_PEDAL])   / 255.0f);
    float brake = 1.0f - (static_cast<float>(data[G29::BRAKE_PEDAL]) / 255.0f);
    float clutch= 1.0f - (static_cast<float>(data[G29::CLUTCH_PEDAL])/ 255.0f);
    state.throttle_position.store(std::clamp(gas,   0.0f, 1.0f));
    state.brake_position.store(   std::clamp(brake, 0.0f, 1.0f));
    state.clutch_position.store(  std::clamp(clutch,0.0f, 1.0f));

    uint8_t b1 = data[G29::BUTTONS_1];
    uint8_t b2 = data[G29::BUTTONS_2];
    uint8_t dpad = data[G29::BUTTONS_3] & 0x0F;

    // ----- Rising-edge button detection -----

    auto rising = [](uint8_t cur, uint8_t prev, uint8_t mask) -> bool {
        return (cur & mask) && !(prev & mask);
    };

    // X = ignition toggle
    if (rising(b1, prev_buttons1_, G29::BTN_X)) {
        state.ignition_on.store(!state.ignition_on.load());
    }
    // Square = starter
    state.starter_engaged.store((b1 & G29::BTN_SQUARE) != 0);

    // Circle = cycle engine type
    if (rising(b1, prev_buttons1_, G29::BTN_CIRCLE)) {
        state.engine_type.store((state.engine_type.load() + 1) % 8);
    }
    // Triangle = cycle induction
    if (rising(b1, prev_buttons1_, G29::BTN_TRIANGLE)) {
        state.forced_induction_type.store((state.forced_induction_type.load() + 1) % 4);
    }
    // R2 = gear whine toggle
    if (rising(b1, prev_buttons1_, G29::BTN_R2)) {
        float cur = state.gear_whine_intensity.load();
        state.gear_whine_intensity.store(cur > 0.0f ? 0.0f : 1.0f);
    }
    // L2 = BOV trigger
    if (rising(b1, prev_buttons1_, G29::BTN_L2)) {
        state.bov_triggered.store(true);
    }

    // Share = reset
    if (rising(b2, prev_buttons2_, G29::BTN_SHARE)) {
        state.rpm.store(800.0f);
        state.throttle_position.store(0.0f);
        state.current_gear.store(1);
    }
    // Options = dyno toggle
    if (rising(b2, prev_buttons2_, G29::BTN_OPTIONS)) {
        state.dyno_active.store(!state.dyno_active.load());
    }

    // Paddle shifts
    handlePaddleShift(b2, state);

    // D-pad
    if (dpad != prev_dpad_) {
        if (dpad == G29::DPAD_UP) {
            // Idle adjust up
            float r = state.dyno_hold_rpm.load();
            state.dyno_hold_rpm.store(r + 50.0f);
        } else if (dpad == G29::DPAD_DOWN) {
            float r = state.dyno_hold_rpm.load();
            state.dyno_hold_rpm.store(std::max(600.0f, r - 50.0f));
        } else if (dpad == G29::DPAD_LEFT) {
            // Toggle recording
            state.recording_active.store(!state.recording_active.load());
        } else if (dpad == G29::DPAD_RIGHT) {
            // Toggle surround mode
            int mode = state.audio_channel_mode.load();
            state.audio_channel_mode.store((mode + 1) % 3);
        }
    }

    prev_buttons1_ = b1;
    prev_buttons2_ = b2;
    prev_dpad_ = dpad;
}

void G29Driver::handlePaddleShift(uint8_t buttons2, SimState& state) {
    bool up   = (buttons2 & G29::BTN_R_PADDLE) != 0;
    bool down = (buttons2 & G29::BTN_L_PADDLE) != 0;

    // Rising edge: up-shift
    if (up && !prev_paddle_up_) {
        int g = state.current_gear.load();
        if (g < 6) state.current_gear.store(g + 1);
    }
    // Rising edge: down-shift
    if (down && !prev_paddle_down_) {
        int g = state.current_gear.load();
        if (g > 0) state.current_gear.store(g - 1); // 0 = neutral
    }

    prev_paddle_up_ = up;
    prev_paddle_down_ = down;
}
