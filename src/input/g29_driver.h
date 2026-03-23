#pragma once
#include <atomic>
#include <thread>
#include <cstdint>
#include "input/g29_mappings.h"

struct hid_device_;
typedef hid_device_ hid_device;

struct SimState;

class G29Driver {
public:
    G29Driver() = default;
    ~G29Driver();

    /// Attempt to open the G29 via hidapi (tries PS3 then PS4 PID).
    /// Returns true on success.
    bool connect();

    /// Disconnect and release the HID device.
    void disconnect();

    /// Start the background polling thread (~100 Hz).
    void startPolling(SimState& state);

    /// Stop the background polling thread.
    void stopPolling();

    /// Whether the device is currently connected.
    bool isConnected() const { return device_ != nullptr; }

    /// Raw handle (for FFB commands).
    hid_device* getDevice() const { return device_; }

private:
    hid_device* device_ = nullptr;
    std::thread poll_thread_;
    std::atomic<bool> running_{false};

    // Previous button states for edge detection
    uint8_t prev_buttons1_ = 0;
    uint8_t prev_buttons2_ = 0;
    uint8_t prev_dpad_ = G29::DPAD_NONE;
    bool prev_paddle_up_ = false;
    bool prev_paddle_down_ = false;

    /// Main poll loop executed on the background thread.
    void pollLoop(SimState& state);

    /// Parse a single 64-byte HID report and update SimState.
    void parseReport(const uint8_t* data, int length, SimState& state);

    /// Handle paddle-shift with rising-edge debounce.
    void handlePaddleShift(uint8_t buttons2, SimState& state);
};
