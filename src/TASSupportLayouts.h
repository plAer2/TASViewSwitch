#pragma once

#include <BML/BMLAll.h>

#include <cstdint>

namespace tasview::tassupport {

// Known public class layouts of TASSupport. The Mod reads TASSupport's public
// m_State and m_CurrentRecord fields because TASSupport does not expose an
// inter-Mod playback API.
enum class Layout {
    Unsupported,
    Legacy2024_10, // 2024-10 rewrite: author "Gamepiaynmo & Kakuty"
    Legacy2024_12, // 2024-12 refactor: author "Kakuty & Gamepiaynmo"
    Current2025,   // 2025 refactor: author "Kakuty & Gamepiaynmo"
};

struct PlaybackState {
    bool stateValid = false;
    int state = 0;
    bool playing = false;
    int64_t frame = 0;
    int64_t length = 0;
};

const char *LayoutName(Layout layout) noexcept;

// Probes verify the class offset using TASSupport's default key-binding fields
// and the m_State range. They are called once, during OnLoad, before a level
// starts and before TASSupport can rebind its keys.
bool ProbeLegacy2024_10(IMod *mod) noexcept;
PlaybackState ReadLegacy2024_10(IMod *mod) noexcept;

bool ProbeLegacy2024_12(IMod *mod) noexcept;
PlaybackState ReadLegacy2024_12(IMod *mod) noexcept;

bool ProbeCurrent2025(IMod *mod) noexcept;
PlaybackState ReadCurrent2025(IMod *mod) noexcept;

} // namespace tasview::tassupport
