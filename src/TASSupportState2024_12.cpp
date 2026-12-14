#include "TASSupportLayouts.h"

#include "../third_party/TASSupport2024-12/TASSupport.h"

namespace tasview::tassupport {
namespace {

bool StateInRange(int state) noexcept {
    return state >= TAS_IDLE && state <= (TAS_PLAYING | TAS_RECORDING);
}

bool KeysAreDefaults(const TASSupport *tas) noexcept {
    return tas->m_KeyUp == CKKEY_UP &&
           tas->m_KeyDown == CKKEY_DOWN &&
           tas->m_KeyLeft == CKKEY_LEFT &&
           tas->m_KeyRight == CKKEY_RIGHT &&
           tas->m_KeyShift == CKKEY_LSHIFT &&
           tas->m_KeySpace == CKKEY_SPACE;
}

} // namespace

bool ProbeLegacy2024_12(IMod *mod) noexcept {
    if (!mod)
        return false;
    const auto *tas = static_cast<const TASSupport *>(mod);
    return StateInRange(tas->m_State) && KeysAreDefaults(tas);
}

PlaybackState ReadLegacy2024_12(IMod *mod) noexcept {
    PlaybackState result;
    if (!mod)
        return result;

    const auto *tas = static_cast<const TASSupport *>(mod);
    result.state = tas->m_State;
    result.stateValid = StateInRange(result.state);
    if (!result.stateValid)
        return result;

    result.playing = (result.state & TAS_PLAYING) != 0;
    if (result.playing && tas->m_CurrentRecord) {
        result.frame = static_cast<int64_t>(tas->m_CurrentRecord->GetFrameIndex());
        result.length = static_cast<int64_t>(tas->m_CurrentRecord->GetFrameCount());
    }
    return result;
}

} // namespace tasview::tassupport
