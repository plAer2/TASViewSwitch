#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "YawMath.h"

namespace tasview {

// The cfg can describe at most this many switches. This only bounds the
// generated cfg entries and the per-playback work; it is far above what a
// normal TAS needs.
inline constexpr int kMaxSwitchCount = 256;

inline constexpr int64_t kFirstValidFrame = 1;
inline constexpr float kMaxSwitchAngle = 180.0f;
inline constexpr float kAngleTolerance = 0.0001f;

struct RawSwitch {
    int number = 0;            // 1-based switch number from the cfg
    int64_t frame = 0;         // 1-based TAS playback frame
    float angleDegrees = 0.0f; // signed yaw delta
};

struct SwitchEvent {
    int64_t frame = 0;
    float angleDegrees = 0.0f;
    int number = 0;
};

struct RejectedSwitch {
    int number = 0;
    const char *reason = "";
};

struct ScheduleBuild {
    std::vector<SwitchEvent> events;
    std::vector<RejectedSwitch> rejected;
};

// Validates every entry and sorts the valid switches by playback frame. Entries
// sharing a frame stay in cfg order via their switch number.
inline ScheduleBuild BuildSchedule(const std::vector<RawSwitch> &raw) {
    ScheduleBuild result;
    result.events.reserve(raw.size());

    for (const RawSwitch &item : raw) {
        if (item.frame < kFirstValidFrame) {
            result.rejected.push_back({item.number, "frame must be at least 1"});
            continue;
        }
        if (!std::isfinite(item.angleDegrees)) {
            result.rejected.push_back({item.number, "angle is not a finite number"});
            continue;
        }
        if (item.angleDegrees < -kMaxSwitchAngle - kAngleTolerance ||
            item.angleDegrees > kMaxSwitchAngle + kAngleTolerance) {
            result.rejected.push_back({item.number, "angle must be between -180 and 180 degrees"});
            continue;
        }

        float angle = item.angleDegrees;
        if (angle > kMaxSwitchAngle)
            angle = kMaxSwitchAngle;
        else if (angle < -kMaxSwitchAngle)
            angle = -kMaxSwitchAngle;

        result.events.push_back({item.frame, angle, item.number});
    }

    std::stable_sort(result.events.begin(), result.events.end(),
                     [](const SwitchEvent &a, const SwitchEvent &b) {
                         if (a.frame != b.frame)
                             return a.frame < b.frame;
                         return a.number < b.number;
                     });
    return result;
}

// Tracks how much yaw a playback has accumulated. Every event is applied once:
// ApplyThrough(frame) is idempotent after the frame has been reached.
class Schedule {
public:
    void SetEvents(std::vector<SwitchEvent> events) {
        m_Events = std::move(events);
        Reset();
    }

    void Reset() {
        m_NextEvent = 0;
        m_YawDegrees = 0.0f;
        m_RawYawDegrees = 0.0f;
    }

    // Applies all not-yet-applied events whose frame is <= frame. Returns the
    // number of switches applied by this call.
    std::size_t ApplyThrough(int64_t frame) {
        std::size_t applied = 0;
        while (m_NextEvent < m_Events.size() && m_Events[m_NextEvent].frame <= frame) {
            m_YawDegrees = NormalizeAngleDegrees(m_YawDegrees + m_Events[m_NextEvent].angleDegrees);
            m_RawYawDegrees += m_Events[m_NextEvent].angleDegrees;
            ++m_NextEvent;
            ++applied;
        }
        return applied;
    }

    // Rebuilds the accumulated yaw for the current playback position. Used when
    // the cfg changes during playback so the new schedule takes effect at once.
    void RecomputeAt(int64_t frame) {
        Reset();
        ApplyThrough(frame);
    }

    float YawDegrees() const noexcept { return m_YawDegrees; }
    // Continuous sum of all applied angles. The easing spring follows this so
    // repeated turns keep their direction (e.g. +90, +90, +90 = +270) instead
    // of taking a shortest path through the wrapped -90.
    float RawYawDegrees() const noexcept { return m_RawYawDegrees; }
    std::size_t NextEventIndex() const noexcept { return m_NextEvent; }
    std::size_t AppliedCount() const noexcept { return m_NextEvent; }
    std::size_t EventCount() const noexcept { return m_Events.size(); }
    const std::vector<SwitchEvent> &Events() const noexcept { return m_Events; }

private:
    std::vector<SwitchEvent> m_Events;
    std::size_t m_NextEvent = 0;
    float m_YawDegrees = 0.0f;
    float m_RawYawDegrees = 0.0f;
};

} // namespace tasview
