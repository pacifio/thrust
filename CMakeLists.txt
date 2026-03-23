cmake_minimum_required(VERSION 3.20)
project(engine-sound-sim VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Find system packages
# Force Homebrew's SDL2 — avoid duplicate symbol warnings from
# /Library/Frameworks/SDL2.framework when both are installed.
set(CMAKE_FIND_FRAMEWORK NEVER)
find_package(SDL2 REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2_TTF REQUIRED SDL2_ttf)
pkg_check_modules(HIDAPI REQUIRED hidapi)
pkg_check_modules(SNDFILE REQUIRED sndfile)
find_package(nlohmann_json REQUIRED)

# Core simulation library (static)
add_library(engine-sim-core STATIC
    src/core/engine.cpp
    src/core/cylinder.cpp
    src/core/crankshaft.cpp
    src/core/throttle.cpp
    src/core/transmission.cpp
    src/core/flywheel.cpp
    src/core/governor.cpp
    src/core/forced_induction.cpp
    src/core/fuel.cpp
    src/core/engine_presets.cpp
)

target_include_directories(engine-sim-core PUBLIC src/)

# Audio synthesis library (static)
add_library(engine-sim-audio STATIC
    src/audio/synthesizer.cpp
    src/audio/impulse_generator.cpp
    src/audio/convolution_filter.cpp
    src/audio/comb_filter.cpp
    src/audio/low_pass_filter.cpp
    src/audio/high_pass_filter.cpp
    src/audio/jitter_filter.cpp
    src/audio/delay_line.cpp
    src/audio/turbo_audio.cpp
    src/audio/supercharger_audio.cpp
    src/audio/gear_whine.cpp
    src/audio/crackle_library.cpp
    src/audio/spatial_mixer.cpp
    src/audio/wav_writer.cpp
    src/audio/audio_buffer.cpp
    src/audio/wav_loader.cpp
)

target_include_directories(engine-sim-audio PUBLIC src/)
target_include_directories(engine-sim-audio PUBLIC ${SNDFILE_INCLUDE_DIRS})
target_link_libraries(engine-sim-audio PUBLIC ${SNDFILE_LIBRARIES})

# Input library (static)
add_library(engine-sim-input STATIC
    src/input/g29_driver.cpp
    src/input/force_feedback.cpp
    src/input/keyboard_fallback.cpp
)

target_include_directories(engine-sim-input PUBLIC src/ ${HIDAPI_INCLUDE_DIRS})
target_link_libraries(engine-sim-input PUBLIC ${HIDAPI_LIBRARIES})

# HUD library (static)
add_library(engine-sim-hud STATIC
    src/hud/hud_renderer.cpp
    src/hud/gauge.cpp
    src/hud/bar_gauge.cpp
    src/hud/gear_display.cpp
    src/hud/engine_label.cpp
    src/hud/font_renderer.cpp
)

target_include_directories(engine-sim-hud PUBLIC src/ ${SDL2_TTF_INCLUDE_DIRS})
target_link_libraries(engine-sim-hud PUBLIC ${SDL2_TTF_LIBRARIES})

# Dyno library (static)
add_library(engine-sim-dyno STATIC
    src/dyno/dyno_controller.cpp
    src/dyno/torque_chart.cpp
    src/dyno/dyno_hud.cpp
)

target_include_directories(engine-sim-dyno PUBLIC src/)

# Main executable
add_executable(engine-sound-sim src/main.cpp)

target_link_libraries(engine-sound-sim
    engine-sim-core
    engine-sim-audio
    engine-sim-input
    engine-sim-hud
    engine-sim-dyno
    SDL2::SDL2
    ${SDL2_TTF_LIBRARIES}
    ${HIDAPI_LIBRARIES}
    ${SNDFILE_LIBRARIES}
    nlohmann_json::nlohmann_json
    pthread
)

target_include_directories(engine-sound-sim PRIVATE
    src/
    ${SDL2_TTF_INCLUDE_DIRS}
    ${HIDAPI_INCLUDE_DIRS}
    ${SNDFILE_INCLUDE_DIRS}
)
