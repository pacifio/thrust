#pragma once

struct hid_device_;
typedef hid_device_ hid_device;

namespace ForceFeedback {

/// Send a constant-force effect.  strength in [-1, 1].
void setConstantForce(hid_device* dev, float strength);

/// Configure the auto-center spring.  strength [0,1], rate [0,1].
void setAutoCenter(hid_device* dev, float strength, float rate);

/// Fire a one-shot rumble.  intensity [0,1], duration in ms.
void triggerRumble(hid_device* dev, float intensity, int duration_ms);

/// Turn off all force-feedback effects.
void forceOff(hid_device* dev);

/// Map engine RPM to a subtle vibration on the wheel.
void updateEngineVibration(hid_device* dev, float rpm, float redline);

} // namespace ForceFeedback
