#include "SwitchSchedule.h"
#include "YawMath.h"
#include "YawRamp.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>

namespace {

struct Vec3 {
    float x, y, z;
};

int g_Failures = 0;

#define CHECK(condition)                                                                      \
    do {                                                                                      \
        if (!(condition)) {                                                                   \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition);                  \
            ++g_Failures;                                                                     \
        }                                                                                     \
    } while (false)

void CheckNear(float actual, float expected, float tolerance = 0.001f) {
    CHECK(std::fabs(actual - expected) <= tolerance);
}

void CheckVec(const Vec3 &actual, float x, float y, float z) {
    CheckNear(actual.x, x);
    CheckNear(actual.y, y);
    CheckNear(actual.z, z);
}

void TestAngleNormalization() {
    CheckNear(tasview::NormalizeAngleDegrees(0.0f), 0.0f);
    CheckNear(tasview::NormalizeAngleDegrees(180.0f), 180.0f);
    CheckNear(tasview::NormalizeAngleDegrees(-180.0f), -180.0f);
    CheckNear(tasview::NormalizeAngleDegrees(270.0f), -90.0f);
    CheckNear(tasview::NormalizeAngleDegrees(-270.0f), 90.0f);
    CheckNear(tasview::NormalizeAngleDegrees(360.0f), 0.0f);
    CheckNear(tasview::NormalizeAngleDegrees(540.0f), 180.0f);
    CheckNear(tasview::NormalizeAngleDegrees(std::numeric_limits<float>::quiet_NaN()), 0.0f);
}

void TestYawDirection() {
    constexpr float kRightAngle = tasview::kPi / 2.0f;

    // A camera behind the target looking along +Z is at (0, 0, -d). A positive
    // switch moves it to the target's right side, matching ControlDirCamera's
    // Camera_Position_Right convention.
    CheckVec(tasview::RotateYawRight(Vec3{0.0f, 0.0f, -1.0f}, kRightAngle), 1.0f, 0.0f, 0.0f);
    CheckVec(tasview::RotateYawRight(Vec3{0.0f, 0.0f, -22.0f}, kRightAngle), 22.0f, 0.0f, 0.0f);

    // The camera's forward axis likewise turns with the position offset.
    CheckVec(tasview::RotateYawRight(Vec3{0.0f, 0.0f, 1.0f}, kRightAngle), -1.0f, 0.0f, 0.0f);
    CheckVec(tasview::RotateYawRight(Vec3{1.0f, 0.0f, 0.0f}, kRightAngle), 0.0f, 0.0f, 1.0f);
}

void TestYawIsRigid() {
    const Vec3 base{2.0f, 3.0f, 4.0f};
    const float lengthSquared = base.x * base.x + base.y * base.y + base.z * base.z;

    for (float degrees : {-180.0f, -135.0f, -17.5f, 0.0f, 33.0f, 90.0f, 180.0f}) {
        const Vec3 rotated = tasview::RotateYawRightDegrees(base, degrees);
        CheckNear(rotated.y, base.y);
        CheckNear(rotated.x * rotated.x + rotated.y * rotated.y + rotated.z * rotated.z,
                  lengthSquared);
    }

    const Vec3 fullTurn = tasview::RotateYawRightDegrees(base, 360.0f);
    CheckVec(fullTurn, base.x, base.y, base.z);
}

void TestScheduleBuild() {
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const std::vector<tasview::RawSwitch> raw = {
        {1, 20, 45.0f},
        {2, 5, -90.0f},
        {3, 0, 10.0f},              // rejected: frame 0
        {4, 10, 200.0f},            // rejected: angle > 180
        {5, 5, 180.0f},
        {6, 5, -180.0f},
        {7, 11, nan},               // rejected: not finite
        {8, 10, 180.00005f},        // tolerated and clamped to 180
        {9, 12, -180.00005f},       // tolerated and clamped to -180
        {10, 5, -90.00005f},
    };

    const tasview::ScheduleBuild build = tasview::BuildSchedule(raw);
    CHECK(build.events.size() == 7);
    CHECK(build.rejected.size() == 3);

    // Sorted by frame, then by cfg number for equal frames.
    CHECK(build.events[0].frame == 5 && build.events[0].number == 2);
    CHECK(build.events[1].frame == 5 && build.events[1].number == 5);
    CHECK(build.events[2].frame == 5 && build.events[2].number == 6);
    CHECK(build.events[3].frame == 5 && build.events[3].number == 10);
    CHECK(build.events[4].frame == 10 && build.events[4].number == 8);
    CHECK(build.events[5].frame == 12 && build.events[5].number == 9);
    CHECK(build.events[6].frame == 20 && build.events[6].number == 1);

    CheckNear(build.events[4].angleDegrees, 180.0f);
    CheckNear(build.events[5].angleDegrees, -180.0f);

    bool rejectedFrame = false;
    bool rejectedHighAngle = false;
    bool rejectedNan = false;
    for (const tasview::RejectedSwitch &item : build.rejected) {
        if (item.number == 3)
            rejectedFrame = true;
        if (item.number == 4)
            rejectedHighAngle = true;
        if (item.number == 7)
            rejectedNan = true;
    }
    CHECK(rejectedFrame && rejectedHighAngle && rejectedNan);
}

void TestScheduleApplication() {
    std::vector<tasview::RawSwitch> raw = {
        {1, 5, -90.0f},
        {2, 5, 180.0f},
        {3, 5, -180.0f},
        {4, 10, 180.0f},
    };
    tasview::Schedule schedule;
    schedule.SetEvents(tasview::BuildSchedule(raw).events);

    CHECK(schedule.EventCount() == 4);
    CHECK(schedule.ApplyThrough(0) == 0);
    CHECK(schedule.ApplyThrough(4) == 0);
    CHECK(schedule.ApplyThrough(5) == 3);
    CheckNear(schedule.YawDegrees(), -90.0f);
    CHECK(schedule.ApplyThrough(5) == 0); // idempotent for the same frame
    CheckNear(schedule.YawDegrees(), -90.0f);

    CHECK(schedule.ApplyThrough(9) == 0);
    CHECK(schedule.ApplyThrough(10) == 1);
    CheckNear(schedule.YawDegrees(), 90.0f);
    CHECK(schedule.ApplyThrough(1000) == 0);

    schedule.RecomputeAt(6);
    CheckNear(schedule.YawDegrees(), -90.0f);
    CHECK(schedule.AppliedCount() == 3);

    schedule.RecomputeAt(0);
    CheckNear(schedule.YawDegrees(), 0.0f);
    CHECK(schedule.AppliedCount() == 0);
}

void TestCumulativeWrap() {
    const std::vector<tasview::RawSwitch> raw = {
        {1, 1, 90.0f},
        {2, 2, 90.0f},
        {3, 3, 100.0f},
    };
    tasview::Schedule schedule;
    schedule.SetEvents(tasview::BuildSchedule(raw).events);

    schedule.ApplyThrough(1);
    CheckNear(schedule.YawDegrees(), 90.0f);
    schedule.ApplyThrough(2);
    CheckNear(schedule.YawDegrees(), 180.0f);
    schedule.ApplyThrough(3);
    CheckNear(schedule.YawDegrees(), -80.0f);
}

void TestUnwrappedScheduleYaw() {
    const std::vector<tasview::RawSwitch> raw = {
        {1, 1, 90.0f},
        {2, 2, 90.0f},
        {3, 3, 90.0f},
    };
    tasview::Schedule schedule;
    schedule.SetEvents(tasview::BuildSchedule(raw).events);
    schedule.ApplyThrough(1);
    CheckNear(schedule.RawYawDegrees(), 90.0f);
    schedule.ApplyThrough(2);
    CheckNear(schedule.RawYawDegrees(), 180.0f);
    schedule.ApplyThrough(3);
    CheckNear(schedule.RawYawDegrees(), 270.0f);
    CheckNear(schedule.YawDegrees(), -90.0f);
}

void TestYawRampNativeSpeed() {
    tasview::YawRamp at264;
    at264.SetTurnTimeFor90(250);
    at264.Reset(0.0f);
    at264.SetTarget(90.0f);
    for (int i = 0; i < 65; ++i)
        at264.Advance(1.0f / 264.0f);
    CheckNear(at264.PositionDegrees(), 88.636f, 0.01f);
    CHECK(!at264.IsSettled());
    at264.Advance(1.0f / 264.0f);
    CheckNear(at264.PositionDegrees(), 90.0f);
    CHECK(at264.IsSettled());

    tasview::YawRamp at132;
    at132.SetTurnTimeFor90(250);
    at132.Reset(0.0f);
    at132.SetTarget(90.0f);
    for (int i = 0; i < 33; ++i)
        at132.Advance(1.0f / 132.0f);
    CheckNear(at132.PositionDegrees(), 90.0f);
    CHECK(at132.IsSettled());
}

void TestYawRampRetarget() {
    tasview::YawRamp ramp;
    ramp.SetTurnTimeFor90(250);
    ramp.Reset(0.0f);
    ramp.SetTarget(90.0f);
    for (int i = 0; i < 30; ++i)
        ramp.Advance(1.0f / 264.0f);
    CheckNear(ramp.PositionDegrees(), 40.909f, 0.01f);
    CHECK(!ramp.IsSettled());

    // Retarget back to zero mid-flight without overshooting.
    ramp.SetTarget(0.0f);
    ramp.Advance(1.0f / 264.0f);
    CheckNear(ramp.PositionDegrees(), 39.545f, 0.01f);

    for (int i = 0; i < 30; ++i)
        ramp.Advance(1.0f / 264.0f);
    CheckNear(ramp.PositionDegrees(), 0.0f);
    CHECK(ramp.IsSettled());
}

void TestYawRampInstant() {
    tasview::YawRamp ramp;
    ramp.SetTurnTimeFor90(0);
    ramp.Reset(0.0f);
    ramp.SetTarget(90.0f);
    CHECK(ramp.IsSettled());
    CheckNear(ramp.PositionDegrees(), 90.0f);
}

void TestYawRampNoOvershoot() {
    tasview::YawRamp ramp;
    ramp.SetTurnTimeFor90(250);
    ramp.Reset(0.0f);
    ramp.SetTarget(180.0f);
    float previous = ramp.PositionDegrees();
    for (int i = 0; i < 500; ++i) {
        ramp.Advance(1.0f / 264.0f);
        CHECK(ramp.PositionDegrees() >= previous);
        CHECK(ramp.PositionDegrees() <= 180.0f);
        previous = ramp.PositionDegrees();
    }
    CheckNear(ramp.PositionDegrees(), 180.0f);
    CHECK(ramp.IsSettled());
}

} // namespace

int main() {
    TestAngleNormalization();
    TestYawDirection();
    TestYawIsRigid();
    TestScheduleBuild();
    TestScheduleApplication();
    TestCumulativeWrap();
    TestUnwrappedScheduleYaw();
    TestYawRampNativeSpeed();
    TestYawRampRetarget();
    TestYawRampInstant();
    TestYawRampNoOvershoot();

    if (g_Failures != 0) {
        std::printf("%d check(s) failed.\n", g_Failures);
        return 1;
    }
    std::printf("All TASViewSwitch tests passed.\n");
    return 0;
}
