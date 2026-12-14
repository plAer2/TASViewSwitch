#pragma once

#include <algorithm>
#include <cmath>

namespace tasview {

// Linear yaw ramp for the native visual orientation basis. Ballance's own view
// switch rotates Cam_Orient by 90 degrees at 360 degrees/second: exactly 0.25 s
// (66 frames at 264 fps, 33 at 132 fps). The Mod reproduces that ramp while
// leaving Cam_OrientRef (the control direction reference) untouched.
class YawRamp {
public:
    // Time for a 90 degree sweep. Zero removes the sweep (instant target).
    void SetTurnTimeFor90(int milliseconds) {
        m_TurnMs = std::clamp(milliseconds, 0, 5000);
        m_Instant = m_TurnMs == 0;
        m_SpeedDegreesPerSecond = m_Instant ? 0.0 : 90.0 * 1000.0 / static_cast<double>(m_TurnMs);
        if (m_Instant) {
            m_Position = m_Target;
            m_Settled = true;
        } else {
            m_Settled = m_Position == m_Target;
        }
    }

    void Reset(float positionDegrees = 0.0f) {
        m_Position = positionDegrees;
        m_Target = positionDegrees;
        m_Settled = true;
    }

    void SetTarget(float targetDegrees) {
        if (!std::isfinite(targetDegrees) || targetDegrees == m_Target)
            return;
        m_Target = targetDegrees;
        if (m_Instant) {
            m_Position = m_Target;
            m_Settled = true;
        } else {
            m_Settled = false;
        }
    }

    void Advance(float deltaSeconds) {
        if (m_Instant || m_Settled || !std::isfinite(deltaSeconds) || deltaSeconds <= 0.0f)
            return;

        const double step = m_SpeedDegreesPerSecond * std::min(static_cast<double>(deltaSeconds), 1.0);
        const double remaining = m_Target - m_Position;
        if (std::fabs(remaining) <= step) {
            m_Position = m_Target;
            m_Settled = true;
        } else {
            m_Position += remaining > 0.0f ? step : -step;
            m_Settled = false;
        }
    }

    float PositionDegrees() const noexcept { return static_cast<float>(m_Position); }
    float TargetDegrees() const noexcept { return static_cast<float>(m_Target); }
    float SpeedDegreesPerSecond() const noexcept { return static_cast<float>(m_SpeedDegreesPerSecond); }
    int TurnTimeFor90() const noexcept { return m_TurnMs; }
    bool IsSettled() const noexcept { return m_Settled; }
    bool IsInstant() const noexcept { return m_Instant; }

private:
    double m_Position = 0.0;
    double m_Target = 0.0;
    double m_SpeedDegreesPerSecond = 360.0;
    int m_TurnMs = 250;
    bool m_Instant = false;
    bool m_Settled = true;
};

} // namespace tasview
