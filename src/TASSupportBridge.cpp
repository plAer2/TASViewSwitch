#include "TASSupportBridge.h"

#include <cctype>
#include <cstring>

namespace {

bool ContainsNoCase(const char *text, const char *needle) {
    if (!text || !needle)
        return false;

    const std::size_t needleLength = std::strlen(needle);
    if (needleLength == 0)
        return true;

    for (const char *start = text; *start; ++start) {
        std::size_t i = 0;
        while (i < needleLength && start[i] &&
               std::tolower(static_cast<unsigned char>(start[i])) ==
                   std::tolower(static_cast<unsigned char>(needle[i]))) {
            ++i;
        }
        if (i == needleLength)
            return true;
    }
    return false;
}

const char *FirstOccurrenceNoCase(const char *text, const char *needle) {
    if (!text || !needle)
        return nullptr;

    const std::size_t needleLength = std::strlen(needle);
    if (needleLength == 0)
        return text;

    for (const char *start = text; *start; ++start) {
        std::size_t i = 0;
        while (i < needleLength && start[i] &&
               std::tolower(static_cast<unsigned char>(start[i])) ==
                   std::tolower(static_cast<unsigned char>(needle[i]))) {
            ++i;
        }
        if (i == needleLength)
            return start;
    }
    return nullptr;
}

} // namespace

namespace tasview::tassupport {

const char *LayoutName(Layout layout) noexcept {
    switch (layout) {
    case Layout::Legacy2024_10:
        return "2024-10";
    case Layout::Legacy2024_12:
        return "2024-12";
    case Layout::Current2025:
        return "2025+";
    case Layout::Unsupported:
    default:
        return "unsupported";
    }
}

} // namespace tasview::tassupport

void TASSupportBridge::Bind(IBML *bml, ILogger *logger) {
    m_BML = bml;
    m_Logger = logger;
}

void TASSupportBridge::Refresh() {
    if (m_Resolved || !m_BML)
        return;

    m_Resolved = true;
    m_Mod = m_BML->FindMod("TASSupport");
    if (!m_Mod) {
        if (m_Logger && !m_WarnedMissing) {
            m_WarnedMissing = true;
            m_Logger->Warn("TASSupport was not found. TASViewSwitch stays inactive until TASSupport is installed.");
        }
        return;
    }

    const char *version = m_Mod->GetVersion();
    const char *author = m_Mod->GetAuthor();
    m_Version = version ? version : "";
    m_Author = author ? author : "";

    // The original 2021 Gamepiaynmo TASSupport has no m_State and a different
    // layout. Every rewritten build credits Kakuty in its author string.
    if (!ContainsNoCase(author, "Kakuty")) {
        if (m_Logger && !m_WarnedLayout) {
            m_WarnedLayout = true;
            m_Logger->Error("TASSupport '%s' (author '%s') is the old layout without Kakuty. Install a rewritten TASSupport from doyaGu/BallanceMods. TASViewSwitch stays inactive.",
                            m_Version.c_str(), m_Author.c_str());
        }
        return;
    }

    using namespace tasview::tassupport;
    using ProbeFn = bool (*)(IMod *);
    struct Candidate {
        Layout layout;
        ProbeFn probe;
    };

    const Candidate legacyFirst[] = {
        {Layout::Legacy2024_10, &ProbeLegacy2024_10},
        {Layout::Legacy2024_12, &ProbeLegacy2024_12},
        {Layout::Current2025, &ProbeCurrent2025},
    };
    const Candidate currentFirst[] = {
        {Layout::Current2025, &ProbeCurrent2025},
        {Layout::Legacy2024_12, &ProbeLegacy2024_12},
        {Layout::Legacy2024_10, &ProbeLegacy2024_10},
    };

    const char *gamepiaynmo = FirstOccurrenceNoCase(author, "Gamepiaynmo");
    const char *kakuty = FirstOccurrenceNoCase(author, "Kakuty");
    const bool legacyOrder = gamepiaynmo && kakuty && gamepiaynmo < kakuty;
    const Candidate *candidates = legacyOrder ? legacyFirst : currentFirst;
    constexpr std::size_t candidateCount = sizeof(legacyFirst) / sizeof(legacyFirst[0]);

    for (std::size_t i = 0; i < candidateCount; ++i) {
        if (candidates[i].probe(m_Mod)) {
            m_Layout = candidates[i].layout;
            if (m_Logger) {
                m_Logger->Info("Using TASSupport %s by %s (layout %s).",
                               m_Version.c_str(), m_Author.c_str(), LayoutName(m_Layout));
            }
            return;
        }
    }

    if (m_Logger && !m_WarnedLayout) {
        m_WarnedLayout = true;
        m_Logger->Error("TASSupport '%s' by '%s' does not match the 2024-10, 2024-12 or 2025+ layouts. Update third_party/TASSupport* and rebuild TASViewSwitch. TASViewSwitch stays inactive.",
                        m_Version.c_str(), m_Author.c_str());
    }
}

TASPlaybackSnapshot TASSupportBridge::Snapshot() {
    TASPlaybackSnapshot snapshot;
    if (!m_Mod || m_Layout == tasview::tassupport::Layout::Unsupported)
        return snapshot;

    using namespace tasview::tassupport;

    PlaybackState state;
    switch (m_Layout) {
    case Layout::Legacy2024_10:
        state = ReadLegacy2024_10(m_Mod);
        break;
    case Layout::Legacy2024_12:
        state = ReadLegacy2024_12(m_Mod);
        break;
    case Layout::Current2025:
        state = ReadCurrent2025(m_Mod);
        break;
    case Layout::Unsupported:
        return snapshot;
    }

    // m_State only ever holds combinations of the three TASState bits. A value
    // outside that set means the layout no longer matches the one compiled
    // here; stop instead of following a possibly corrupted pointer.
    if (!state.stateValid) {
        if (m_Logger && !m_WarnedState) {
            m_WarnedState = true;
            m_Logger->Error("TASSupport returned an unexpected state (%d) with the %s layout. TASViewSwitch stays inactive.",
                            state.state, LayoutName(m_Layout));
        }
        m_Layout = Layout::Unsupported;
        return snapshot;
    }

    snapshot.available = true;
    snapshot.playing = state.playing;
    snapshot.frame = state.frame;
    snapshot.length = state.length;
    return snapshot;
}
