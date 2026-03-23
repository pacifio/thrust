# Thrust — Real-Time Engine Sound Simulator

A real-time engine audio synthesizer built from scratch in C++17. Physically-modeled engine sound generation with per-engine character, SDL2 gauge HUD, and Logitech G29 racing wheel support.

Inspired by [ange-yaghi/engine-sim](https://github.com/ange-yaghi/engine-sim)'s audio synthesis philosophy — cylinder firing pressure waves, exhaust resonance via convolution, comb filter pipe harmonics, adaptive leveling — rebuilt as a lean, macOS-native prototype.

## Demo

Hold **W** to rev. Press **T** to cycle engines. Press **E/Q** to shift gears.

```
┌──────────────────────────────────────────────────┐
│          V8 Supercharged (Hellcat)               │
│                  8 cyl                           │
│                                                  │
│   ╭─── RPM ───╮      3      ╭─ km/h ─╮         │
│   │    4200    │             │   68   │         │
│   ╰────────────╯             ╰────────╯         │
│                                                  │
│   312 HP    640 Nm                               │
│   THR ████████████░░░░  72%                      │
│   BOOST ██████░░░░░░░  8.4 psi                   │
│                                                  │
│  KB  THR:72%  RPM:4200  SC  WHINE  ST            │
└──────────────────────────────────────────────────┘
```

## Features

- **8 Engine Presets** — each with unique exhaust character, harmonic content, and filter tuning
- **Continuous pressure waveform synthesis** — smooth raised-cosine exhaust pulses with per-engine harmonics (no discrete impulse stacking)
- **Time-domain convolution** — shift-register exhaust IR for artifact-free resonance
- **Dual comb filters** — pipe harmonics with per-engine tuned delay and feedback
- **Schroeder allpass reverb** — 4-stage diffusion with per-engine echo character
- **Adaptive leveling filter** — engine-sim style peak-tracking gain control
- **Vehicle dynamics** — mass, aero drag, rolling resistance, gear ratios, clutch
- **Logitech G29 support** — pedals, paddle shifters, force feedback (hidapi)
- **Keyboard fallback** — full control without hardware
- **Turbo spool + BOV** — whistle oscillator and blow-off valve noise burst
- **Supercharger whine** — sawtooth harmonics with meshing noise
- **Straight-cut gear whine** — GTR-style mesh frequency with load modulation
- **WAV recording** — press R to capture output via libsndfile
- **Dyno mode** — PID-controlled RPM hold and automatic sweep

## Engine Presets

| # | Engine | Character |
|---|--------|-----------|
| 1 | **Inline-4 Turbo** (Evo/STI) | Raspy, turbo flutter, 8000 RPM |
| 2 | **V6 NA** (VQ35) | Balanced, smooth, 7500 RPM |
| 3 | **V8 Supercharged** (Hellcat) | Deep burble, SC whine, 6500 RPM |
| 4 | **V12 NA** (Ferrari 812) | Screaming, harmonic-rich, 9000 RPM |
| 5 | **Inline-6 Turbo** (2JZ) | Smooth spool, turbo whoosh, 7800 RPM |
| 6 | **Diesel V8** (Cummins) | Rattle, deep rumble, 4500 RPM |
| 7 | **F1 V10** (Ferrari F2004) | 19,000 RPM scream, straight-cut whine |
| 8 | **V10 NA** (Lexus LFA) | Angel's symphony, 9500 RPM |

## Audio Architecture

```
Crank Angle → Continuous Pressure Waveform (per-cylinder raised cosine + harmonics)
    │
    ├→ DC Block → Derivative Blend → Air Noise Blend
    │
    ├→ Exhaust Path: Convolution IR → Comb × 2 → Warmth Filter → Lowpass
    ├→ Intake Path:  Highpass → Resonance
    ├→ Mechanical:   Filtered noise (subtle)
    │
    ├→ Turbo Whistle + BOV
    ├→ Supercharger Whine
    ├→ Gear Whine
    │
    ├→ Mix → Crackle Overlay
    │
    ├→ Schroeder Reverb (4× allpass diffusion)
    ├→ RPM Volume Curve
    ├→ Adaptive Leveling Filter
    ├→ Antialiasing Lowpass
    │
    └→ Stereo Output (44.1 kHz, float32)
```

## Build

### Requirements

macOS with Homebrew:

```bash
brew install sdl2 sdl2_ttf sdl2_image hidapi cmake nlohmann-json libsndfile
```

### Compile

```bash
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j$(sysctl -n hw.ncpu)
```

### Run

```bash
./engine-sound-sim                              # Default (I4 Turbo)
./engine-sound-sim --preset v8_supercharged     # Hellcat V8
./engine-sound-sim --preset f1                  # F1 V10
./engine-sound-sim --preset lfa                 # Lexus LFA
./engine-sound-sim --preset v12_na              # Ferrari V12
./engine-sound-sim --preset diesel_v8           # Cummins Diesel
./engine-sound-sim --no-g29                     # Force keyboard mode
./engine-sound-sim --dyno-sweep                 # Auto dyno sweep
./engine-sound-sim --record                     # Start recording on launch
```

## Controls

### Keyboard

| Key | Action |
|-----|--------|
| **W** / **Up** | Throttle |
| **S** / **Down** | Brake |
| **A** | Clutch |
| **E** | Upshift |
| **Q** | Downshift |
| **1-6** | Direct gear select |
| **N** | Neutral |
| **T** | Cycle engine preset |
| **F** | Cycle forced induction (NA → Turbo → SC → Twin) |
| **G** | Toggle gear whine |
| **Space** | Trigger blow-off valve |
| **I** | Toggle ignition |
| **K** | Starter (hold) |
| **D** | Toggle dyno mode |
| **H** | Dyno sweep |
| **R** | Toggle WAV recording |
| **M** | Cycle audio mode (Stereo → 5.1) |

### Logitech G29

| Control | Action |
|---------|--------|
| Gas pedal | Throttle |
| Brake pedal | Brake |
| Clutch pedal | Clutch |
| Right paddle | Upshift |
| Left paddle | Downshift |
| X | Toggle ignition |
| Square | Starter (hold) |
| Circle | Cycle engine |
| Triangle | Cycle induction |
| R2 | Toggle gear whine |
| L2 | BOV trigger |
| D-pad Up/Down | Adjust idle RPM / dyno RPM |
| D-pad Left | Toggle recording |
| D-pad Right | Toggle surround |
| Options | Toggle dyno |
| Share | Reset engine |

## Project Structure

```
thrust/
├── CMakeLists.txt
├── src/
│   ├── main.cpp                      # Entry point, SDL2 init, main loop
│   ├── core/                         # Engine simulation physics
│   │   ├── engine.cpp/h              # Continuous torque model, vehicle dynamics
│   │   ├── cylinder.cpp/h            # Firing detection
│   │   ├── crankshaft.cpp/h          # Crank angle tracking
│   │   ├── transmission.cpp/h        # Gear ratios, gear whine calc
│   │   ├── flywheel.cpp/h            # Rotational inertia
│   │   ├── governor.cpp/h            # PID idle controller
│   │   ├── forced_induction.cpp/h    # Turbo spool + supercharger
│   │   ├── fuel.cpp/h                # Rev limiter, fuel types
│   │   ├── throttle.cpp/h            # Throttle body model
│   │   └── engine_presets.cpp/h      # 8 engine configurations
│   ├── audio/                        # Audio synthesis pipeline
│   │   ├── synthesizer.cpp/h         # Master orchestrator
│   │   ├── convolution_filter.cpp/h  # Time-domain shift-register IR
│   │   ├── comb_filter.cpp/h         # Feedback comb (pipe harmonics)
│   │   ├── impulse_generator.cpp/h   # Pressure wave shaping
│   │   ├── low_pass_filter.cpp/h     # Biquad IIR
│   │   ├── high_pass_filter.cpp/h    # Biquad IIR
│   │   ├── delay_line.cpp/h          # Fractional delay (reverb)
│   │   ├── jitter_filter.cpp/h       # Mechanical roughness
│   │   ├── turbo_audio.cpp/h         # Spool whistle + BOV
│   │   ├── supercharger_audio.cpp/h  # Roots whine + harmonics
│   │   ├── gear_whine.cpp/h          # Straight-cut mesh frequency
│   │   ├── crackle_library.cpp/h     # Decel pop sample bank
│   │   ├── spatial_mixer.cpp/h       # 5.1 surround panner
│   │   ├── wav_writer.cpp/h          # libsndfile recording
│   │   ├── wav_loader.cpp/h          # IR file loading
│   │   └── audio_buffer.cpp/h        # Lock-free ring buffer
│   ├── input/                        # Hardware input
│   │   ├── g29_driver.cpp/h          # hidapi G29 interface
│   │   ├── g29_mappings.h            # HID report constants
│   │   ├── force_feedback.cpp/h      # FFB engine vibration
│   │   └── keyboard_fallback.cpp/h   # SDL2 keyboard
│   ├── hud/                          # Gauge display
│   │   ├── hud_renderer.cpp/h        # Master compositor
│   │   ├── gauge.cpp/h               # Circular tachometer/speedo
│   │   ├── bar_gauge.cpp/h           # Throttle/boost bars
│   │   ├── gear_display.cpp/h        # Gear number
│   │   ├── engine_label.cpp/h        # Engine name
│   │   └── font_renderer.cpp/h       # SDL2_ttf text
│   ├── dyno/                         # Dynamometer
│   │   ├── dyno_controller.cpp/h     # PID RPM hold + sweep
│   │   ├── torque_chart.cpp/h        # HP/torque chart renderer
│   │   └── dyno_hud.cpp/h            # Dyno overlay
│   └── util/
│       ├── state.h                   # Lock-free shared state bus
│       ├── math_util.h               # Lerp, clamp, bell curve
│       ├── units.h                   # RPM, PSI, km/h conversions
│       └── ring_buffer.h             # SPSC ring buffer
├── assets/
│   ├── fonts/                        # HUD font
│   ├── presets/                      # Engine config JSON files
│   ├── impulse_responses/            # Exhaust IR WAVs
│   ├── crackle_samples/              # Pop/crackle WAV bank
│   └── recordings/                   # WAV output directory
└── engine-sim/                       # Reference: original engine-sim source
```

## Technical Details

### Thread Model

| Thread | Rate | Purpose |
|--------|------|---------|
| Main | 60 Hz | SDL2 events + HUD rendering |
| Sim | 10,000 Hz | Engine physics, vehicle dynamics |
| Audio | 44,100 Hz | SDL2 callback, synthesis |
| G29 | 100 Hz | HID polling (if connected) |

### Signal Chain (per engine-sim's architecture)

1. **Continuous pressure waveform** — raised-cosine bumps at firing angles with per-engine harmonic shaping (2nd, 3rd harmonics + asymmetry)
2. **DC blocking** — 10 Hz highpass removes accumulated bias
3. **Derivative blend** — 1-6% transient emphasis for attack character
4. **Air noise modulation** — filtered random noise for air flow texture
5. **Exhaust convolution** — time-domain shift-register IR (artifact-free)
6. **Dual comb filters** — two pipe resonance stages for complex harmonics
7. **Warmth filter** — per-engine resonant lowpass (400 Hz V8 → 3000 Hz F1)
8. **Exhaust lowpass** — high-frequency rolloff (2500 Hz V8 → 10000 Hz F1)
9. **Schroeder reverb** — 4-stage allpass diffusion + pre-delay
10. **RPM volume curve** — idle quiet, redline loud (sqrt scaling)
11. **Adaptive leveling** — peak-tracking gain control, attenuation only
12. **Antialiasing** — output lowpass at 0.45× Nyquist

## License

MIT
