// Engine Sound Simulator — main.cpp
// Entry point: SDL2 init, main loop, wire all subsystems

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <iostream>
#include <string>
#include <vector>
#include <cstdio>
#include <thread>
#include <chrono>
#include <atomic>
#include <cstring>
#include <algorithm>

#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif
#ifdef __linux__
#include <unistd.h>
#include <linux/limits.h>
#endif

#include "util/state.h"
#include "core/engine.h"
#include "core/engine_presets.h"
#include "audio/synthesizer.h"
#include "input/g29_driver.h"
#include "input/keyboard_fallback.h"
#include "hud/hud_renderer.h"
#include "dyno/dyno_controller.h"

// ── Resolve assets directory relative to the executable ─────────────────────
static std::string resolveAssetsPath() {
    // Try to find the executable's directory and look for assets/ relative to it.
    std::string exe_dir;
#ifdef __APPLE__
    {
        char buf[1024];
        uint32_t size = sizeof(buf);
        if (_NSGetExecutablePath(buf, &size) == 0) {
            std::string full(buf);
            auto pos = full.rfind('/');
            if (pos != std::string::npos) {
                exe_dir = full.substr(0, pos);
            }
        }
    }
#elif defined(__linux__)
    {
        char buf[PATH_MAX];
        ssize_t len = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
        if (len > 0) {
            buf[len] = '\0';
            std::string full(buf);
            auto pos = full.rfind('/');
            if (pos != std::string::npos) {
                exe_dir = full.substr(0, pos);
            }
        }
    }
#endif

    // Candidate paths in priority order
    std::vector<std::string> candidates;
    if (!exe_dir.empty()) {
        candidates.push_back(exe_dir + "/assets");
        candidates.push_back(exe_dir + "/../assets");
    }
    candidates.push_back("assets");
    candidates.push_back("../assets");

    // Pick the first candidate that contains the font file
    for (const auto& path : candidates) {
        std::string test = path + "/fonts/RobotoMono-Bold.ttf";
        FILE* f = std::fopen(test.c_str(), "r");
        if (f) {
            std::fclose(f);
            return path;
        }
    }

    std::cerr << "WARNING: Could not locate assets directory. "
              << "Font and audio files may fail to load." << std::endl;
    return "assets"; // fallback
}

// ── Constants ──────────────────────────────────────────────────────────────
static constexpr int WINDOW_WIDTH = 720;
static constexpr int WINDOW_HEIGHT = 440;
static constexpr int AUDIO_SAMPLE_RATE = 44100;
static constexpr int AUDIO_BUFFER_SIZE = 512;
static constexpr float SIM_DT = 1.0f / 10000.0f;

// ── Globals ────────────────────────────────────────────────────────────────
static SimState g_state;
static Synthesizer g_synth;
static std::atomic<bool> g_running{true};
static std::atomic<bool> g_sim_running{true};

// ── SDL2 Audio Callback ────────────────────────────────────────────────────
void audioCallback(void* userdata, Uint8* stream, int len) {
    Synthesizer* synth = static_cast<Synthesizer*>(userdata);
    float* output = reinterpret_cast<float*>(stream);
    int samples = len / sizeof(float) / 2; // Stereo
    synth->generateSamples(output, samples);
}

// ── Simulation Thread ──────────────────────────────────────────────────────
void simThread(Engine& engine, DynoController& dyno) {
    using clock = std::chrono::high_resolution_clock;
    auto prev_time = clock::now();
    double accumulator = 0.0;

    while (g_sim_running.load()) {
        auto now = clock::now();
        double elapsed = std::chrono::duration<double>(now - prev_time).count();
        prev_time = now;

        if (elapsed > 0.05) elapsed = 0.05;
        accumulator += elapsed;

        while (accumulator >= SIM_DT) {
            engine.tick(SIM_DT, g_state);
            dyno.tick(SIM_DT, g_state);
            accumulator -= SIM_DT;
        }

        std::this_thread::sleep_for(std::chrono::microseconds(50));
    }
}

// ── Parse Command Line ─────────────────────────────────────────────────────
struct AppConfig {
    std::string preset_name = "inline4_turbo";
    bool no_g29 = false;
    bool surround = false;
    bool record_on_start = false;
    bool dyno_sweep = false;
};

AppConfig parseArgs(int argc, char* argv[]) {
    AppConfig cfg;
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--preset" && i + 1 < argc) {
            cfg.preset_name = argv[++i];
        } else if (arg == "--no-g29") {
            cfg.no_g29 = true;
        } else if (arg == "--surround") {
            cfg.surround = true;
        } else if (arg == "--record") {
            cfg.record_on_start = true;
        } else if (arg == "--dyno-sweep") {
            cfg.dyno_sweep = true;
        }
    }
    return cfg;
}

// ── Main ───────────────────────────────────────────────────────────────────
int main(int argc, char* argv[]) {
    AppConfig config = parseArgs(argc, argv);

    // ── SDL2 Init ──────────────────────────────────────────────────────
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS) != 0) {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << std::endl;
        return 1;
    }

    if (TTF_Init() != 0) {
        std::cerr << "TTF_Init failed: " << TTF_GetError() << std::endl;
        SDL_Quit();
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "Engine Sound Simulator",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WINDOW_WIDTH, WINDOW_HEIGHT,
        SDL_WINDOW_SHOWN
    );
    if (!window) {
        std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << std::endl;
        TTF_Quit();
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        std::cerr << "SDL_CreateRenderer failed: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(window);
        TTF_Quit();
        SDL_Quit();
        return 1;
    }

    // ── Resolve assets path ─────────────────────────────────────────────
    std::string assets_dir = resolveAssetsPath();
    std::cout << "Assets directory: " << assets_dir << std::endl;

    // ── Load Engine Preset ─────────────────────────────────────────────
    Engine engine;
    int preset_index = 0;
    {
        // Normalize target: replace underscores with spaces, lowercase
        std::string target = config.preset_name;
        std::transform(target.begin(), target.end(), target.begin(), ::tolower);
        std::replace(target.begin(), target.end(), '_', ' ');

        for (int i = 0; i < engine_presets::getPresetCount(); i++) {
            EngineConfig cfg = engine_presets::getPresetByIndex(i);
            std::string name = cfg.name;
            std::transform(name.begin(), name.end(), name.begin(), ::tolower);
            if (name.find(target) != std::string::npos) {
                preset_index = i;
                break;
            }
        }
    }
    EngineConfig engine_config = engine_presets::getPresetByIndex(preset_index);
    engine.loadConfig(engine_config);
    g_state.engine_type.store(preset_index);
    g_state.cylinder_count.store(engine_config.cylinder_count);
    g_state.forced_induction_type.store(static_cast<int>(engine_config.forced_induction_type));

    // ── Audio Init ─────────────────────────────────────────────────────
    g_synth.init(g_state, AUDIO_SAMPLE_RATE);
    g_synth.loadEngineConfig(engine_config);
    g_synth.loadCrackleSamples(assets_dir + "/crackle_samples");

    SDL_AudioSpec desired{}, obtained{};
    desired.freq = AUDIO_SAMPLE_RATE;
    desired.format = AUDIO_F32SYS;
    desired.channels = 2;
    desired.samples = AUDIO_BUFFER_SIZE;
    desired.callback = audioCallback;
    desired.userdata = &g_synth;

    SDL_AudioDeviceID audio_device = SDL_OpenAudioDevice(
        nullptr, 0, &desired, &obtained, 0);
    if (audio_device == 0) {
        std::cerr << "SDL_OpenAudioDevice failed: " << SDL_GetError() << std::endl;
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        TTF_Quit();
        SDL_Quit();
        return 1;
    }
    SDL_PauseAudioDevice(audio_device, 0);

    if (config.surround) {
        g_state.audio_channel_mode.store(1);
    }

    // ── G29 Input ──────────────────────────────────────────────────────
    G29Driver g29;
    bool g29_connected = false;
    if (!config.no_g29) {
        g29_connected = g29.connect();
        if (g29_connected) {
            g29.startPolling(g_state);
            std::cout << "G29 connected!" << std::endl;
        } else {
            std::cout << "G29 not found, using keyboard fallback." << std::endl;
        }
    }

    KeyboardFallback keyboard;

    // ── HUD Init ───────────────────────────────────────────────────────
    HudRenderer hud;
    hud.init(renderer, assets_dir);

    // ── Dyno Controller ────────────────────────────────────────────────
    DynoController dyno;
    if (config.dyno_sweep) {
        g_state.ignition_on.store(true);
        g_state.engine_running.store(true);
        g_state.throttle_position.store(1.0f);
        dyno.startSweep(engine_config.idle_rpm + 500,
                        engine_config.redline_rpm - 200, 15.0f);
    }

    if (config.record_on_start) {
        g_state.recording_active.store(true);
    }

    // ── Start ignition by default ──────────────────────────────────────
    g_state.ignition_on.store(true);
    g_state.engine_running.store(true);

    // ── Simulation Thread ──────────────────────────────────────────────
    std::thread sim(simThread, std::ref(engine), std::ref(dyno));

    // ── Main Loop ──────────────────────────────────────────────────────
    SDL_Event event;
    int prev_preset_index = preset_index;

    while (g_running.load()) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                g_running.store(false);
                break;
            }

            keyboard.processEvent(event, g_state);

            // Check if engine_type changed (via keyboard T key or G29)
            int new_type = g_state.engine_type.load();
            if (new_type != prev_preset_index) {
                if (new_type >= 0 && new_type < engine_presets::getPresetCount()) {
                    preset_index = new_type;
                    engine_config = engine_presets::getPresetByIndex(preset_index);
                    engine.loadConfig(engine_config);
                    g_synth.loadEngineConfig(engine_config);
                    g_state.cylinder_count.store(engine_config.cylinder_count);
                    g_state.forced_induction_type.store(static_cast<int>(engine_config.forced_induction_type));
                    prev_preset_index = new_type;
                }
            }

            // Dyno toggle (D key) — handled in keyboard_fallback
            // Dyno sweep (H key) — handled in keyboard_fallback
        }

        keyboard.tick(1.0f / 60.0f, g_state);

        // Debug: print state every second
        static int debug_frame = 0;
        if (++debug_frame % 60 == 0) {
            std::fprintf(stderr, "RPM:%.0f THR:%.2f GEAR:%d SPD:%.1f HP:%.0f BOOST:%.1f\n",
                g_state.rpm.load(), g_state.throttle_position.load(),
                g_state.current_gear.load(), g_state.vehicle_speed_kmh.load(),
                g_state.horsepower.load(), g_state.turbo_psi.load());
        }

        // ── Render ─────────────────────────────────────────────────────
        SDL_SetRenderDrawColor(renderer, 10, 10, 10, 255);
        SDL_RenderClear(renderer);

        hud.render(renderer, g_state, engine_config.name, g29_connected,
                   engine_config.redline_rpm, engine_config.max_boost_psi);

        SDL_RenderPresent(renderer);
    }

    // ── Cleanup ────────────────────────────────────────────────────────
    g_sim_running.store(false);
    sim.join();

    if (g29_connected) {
        g29.stopPolling();
        g29.disconnect();
    }

    SDL_PauseAudioDevice(audio_device, 1);
    SDL_CloseAudioDevice(audio_device);

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    SDL_Quit();

    std::cout << "Engine Sound Simulator shut down cleanly." << std::endl;
    return 0;
}
