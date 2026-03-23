#include "force_feedback.h"

#include <hidapi/hidapi.h>
#include <algorithm>
#include <cstring>
#include <cmath>

namespace ForceFeedback {

// The G29 uses 7-byte HID output reports for force-feedback.
// Slot 0x11 = constant force, 0x13 = auto-center, 0x14 = rumble, etc.
// These byte layouts follow the Logitech extended force feedback protocol.

static void sendReport(hid_device* dev, const uint8_t* data, size_t len) {
    if (!dev) return;
    hid_write(dev, data, len);
}

void setConstantForce(hid_device* dev, float strength) {
    strength = std::clamp(strength, -1.0f, 1.0f);
    // Map [-1, 1] to [0, 255] where 128 = neutral
    uint8_t value = static_cast<uint8_t>((strength * 0.5f + 0.5f) * 255.0f);

    uint8_t report[7] = {};
    report[0] = 0x11;  // constant force slot
    report[1] = 0x08;  // sub-command: set
    report[2] = value;
    report[3] = 0x00;
    report[4] = 0x00;
    report[5] = 0x00;
    report[6] = 0x00;
    sendReport(dev, report, sizeof(report));
}

void setAutoCenter(hid_device* dev, float strength, float rate) {
    strength = std::clamp(strength, 0.0f, 1.0f);
    rate     = std::clamp(rate,     0.0f, 1.0f);

    uint8_t str_byte  = static_cast<uint8_t>(strength * 255.0f);
    uint8_t rate_byte = static_cast<uint8_t>(rate * 255.0f);

    uint8_t report[7] = {};
    report[0] = 0x13;  // auto-center slot
    report[1] = 0x01;  // enable
    report[2] = str_byte;
    report[3] = rate_byte;
    report[4] = 0x00;
    report[5] = 0x00;
    report[6] = 0x00;
    sendReport(dev, report, sizeof(report));
}

void triggerRumble(hid_device* dev, float intensity, int duration_ms) {
    intensity = std::clamp(intensity, 0.0f, 1.0f);
    uint8_t mag = static_cast<uint8_t>(intensity * 255.0f);
    // Duration encoded in 10-ms units, capped to uint8 range
    uint8_t dur = static_cast<uint8_t>(std::min(duration_ms / 10, 255));

    uint8_t report[7] = {};
    report[0] = 0x14;  // rumble slot
    report[1] = 0x01;  // enable
    report[2] = mag;
    report[3] = dur;
    report[4] = 0x00;
    report[5] = 0x00;
    report[6] = 0x00;
    sendReport(dev, report, sizeof(report));
}

void forceOff(hid_device* dev) {
    // Stop all effects
    uint8_t report[7] = {};
    report[0] = 0xF3; // stop-all command
    sendReport(dev, report, sizeof(report));
}

void updateEngineVibration(hid_device* dev, float rpm, float redline) {
    if (!dev || redline <= 0.0f) return;

    float ratio = rpm / redline;
    // Subtle vibration that ramps up near redline
    float intensity = 0.0f;
    if (ratio > 0.7f) {
        intensity = (ratio - 0.7f) / 0.3f; // 0..1 over last 30% of range
        intensity = std::clamp(intensity, 0.0f, 1.0f);
        intensity *= 0.4f; // cap at 40% to keep it subtle
    }

    if (intensity > 0.01f) {
        triggerRumble(dev, intensity, 50); // short pulses
    }
}

} // namespace ForceFeedback
