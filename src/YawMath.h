#pragma once

#include <cmath>

namespace tasview {

inline constexpr float kPi = 3.14159265358979323846f;

// Keeps an angle in the closed interval [-180, 180]. This is done only for the
// accumulated camera offset; individual switches are validated separately.
inline float NormalizeAngleDegrees(float degrees) noexcept {
    if (!std::isfinite(degrees))
        return 0.0f;

    degrees = std::fmod(degrees, 360.0f);
    if (degrees > 180.0f)
        degrees -= 360.0f;
    if (degrees < -180.0f)
        degrees += 360.0f;
    if (degrees == 0.0f)
        return 0.0f;
    return degrees;
}

// Rotates a vector around the world +Y axis in the direction used by
// ControlDirCamera's Camera_Position_Right: a camera offset of (0, 0, -d) (behind
// the target looking toward +Z) moves to (+d, 0, 0) for +90 degrees, i.e. the
// camera swings around to the target's right side.
//
// The helper is templated so the Mod can use VxVector while unit tests can use
// a small plain vector type.
template <typename Vector>
inline Vector RotateYawRight(const Vector &v, float radians) noexcept {
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    return Vector(v.x * c - v.z * s, v.y, v.x * s + v.z * c);
}

template <typename Vector>
inline Vector RotateYawRightDegrees(const Vector &v, float degrees) noexcept {
    return RotateYawRight(v, degrees * (kPi / 180.0f));
}

} // namespace tasview
