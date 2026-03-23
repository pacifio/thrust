#pragma once

#include "core/engine.h"
#include <string>

namespace engine_presets {

/// Inline-4 Turbo (Evo/STI style)
EngineConfig makeInline4Turbo();

/// V6 NA (VQ35 style)
EngineConfig makeV6NA();

/// V8 Supercharged (Hellcat style)
EngineConfig makeV8Supercharged();

/// V12 NA (Ferrari 812 style)
EngineConfig makeV12NA();

/// Inline-6 Turbo (2JZ style)
EngineConfig makeInline6Turbo();

/// Diesel V8 (Cummins/heavy style)
EngineConfig makeDieselV8();

/// F1 V10 (Ferrari F2004 style)
EngineConfig makeF1V10();

/// V10 NA (Lexus LFA style)
EngineConfig makeLFAV10();

/// Get a preset by name (case-insensitive partial match).
/// Returns a default Inline-4 if no match found.
EngineConfig getPresetByName(const std::string& name);

/// Get a preset by index (0-7).
EngineConfig getPresetByIndex(int index);

/// Number of available presets.
int getPresetCount();

} // namespace engine_presets
