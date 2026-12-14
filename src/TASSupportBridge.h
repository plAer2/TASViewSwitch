#pragma once

#include <BML/BMLAll.h>

#include <cstdint>
#include <string>

#include "TASSupportLayouts.h"

struct TASPlaybackSnapshot {
    bool available = false;
    bool playing = false;
    int64_t frame = 0;
    int64_t length = 0;
};

// Reads the playback state of the TASSupport Mod.
//
// TASSupport does not publish its playback state through a loader interface.
// The rewritten TASSupport keeps m_State and m_CurrentRecord public, so this
// bridge reads them through the matching class layout. Three layouts exist in
// the wild:
//
//   2024-10 (author "Gamepiaynmo & Kakuty")
//   2024-12 (author "Kakuty & Gamepiaynmo")
//   2025+   (author "Kakuty & Gamepiaynmo")
//
// Each layout's probe checks the default key-binding fields and m_State before
// the layout is accepted. The original 2021 Gamepiaynmo TASSupport has no
// Kakuty in its author and no m_State, so it is rejected explicitly.
class TASSupportBridge {
public:
    TASSupportBridge() = default;

    void Bind(IBML *bml, ILogger *logger);
    void Refresh();

    bool Available() const noexcept {
        return m_Layout != tasview::tassupport::Layout::Unsupported;
    }
    const std::string &Version() const noexcept { return m_Version; }
    const std::string &Author() const noexcept { return m_Author; }

    TASPlaybackSnapshot Snapshot();

private:
    IBML *m_BML = nullptr;
    ILogger *m_Logger = nullptr;
    IMod *m_Mod = nullptr;
    std::string m_Version;
    std::string m_Author;
    tasview::tassupport::Layout m_Layout = tasview::tassupport::Layout::Unsupported;
    bool m_Resolved = false;
    bool m_WarnedMissing = false;
    bool m_WarnedLayout = false;
    bool m_WarnedState = false;
};
