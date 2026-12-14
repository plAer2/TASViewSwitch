#include "TASViewSwitch.h"

#include "YawMath.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <utility>

namespace {

bool EqualsNoCase(const char *a, const char *b) {
    if (!a || !b)
        return false;
    while (*a && *b) {
        char ca = *a++;
        char cb = *b++;
        if (ca >= 'A' && ca <= 'Z')
            ca = static_cast<char>(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z')
            cb = static_cast<char>(cb - 'A' + 'a');
        if (ca != cb)
            return false;
    }
    return *a == *b;
}

bool IsSwitchKey(const char *key) {
    return std::strcmp(key, "Count") == 0 ||
           std::strncmp(key, "Frame_", 6) == 0 ||
           std::strncmp(key, "Angle_", 6) == 0;
}

float QuaternionAngle(const VxQuaternion &a, const VxQuaternion &b) {
    const float normA = std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z + a.w * a.w);
    const float normB = std::sqrt(b.x * b.x + b.y * b.y + b.z * b.z + b.w * b.w);
    if (normA <= 1e-8f || normB <= 1e-8f)
        return 3.14159265358979323846f;
    const float dot = (a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w) / (normA * normB);
    const float c = std::clamp(std::fabs(dot), 0.0f, 1.0f);
    return 2.0f * std::acos(c);
}

constexpr float kNativeTurnOrientationEpsilon = 0.0005f;
constexpr float kNativeTurnTimeoutSeconds = 0.5f;

} // namespace

IMod *BMLEntry(IBML *bml) {
    return new TASViewSwitch(bml);
}

void BMLExit(IMod *mod) {
    delete mod;
}

void TASViewSwitch::OnLoad() {
    ILogger *log = GetLogger();
    m_TASSupport.Bind(m_BML, log);

    m_Config = GetConfig();
    m_Config->SetCategoryComment("General", "TAS View Switch - master switch");

    m_EnabledProperty = m_Config->GetProperty("General", "Enabled");
    m_EnabledProperty->SetComment(
        "Master switch. Even when true the camera only changes while TASSupport is playing a TAS file.");
    m_EnabledProperty->SetDefaultBoolean(true);

    m_Config->SetCategoryComment(
        "Switch",
        "Camera switches. Count is the number of entries; entry i uses Frame_i and Angle_i.");
    m_CountProperty = m_Config->GetProperty("Switch", "Count");
    m_CountProperty->SetComment(
        "Number of camera switches, 0-256. For each i = 1..Count set Frame_i and Angle_i.");
    m_CountProperty->SetDefaultInteger(0);

    m_Config->SetCategoryComment(
        "Easing",
        "Visual camera turn timing. Native Ballance turns at 360 degrees/second (0.25 s per 90 degrees). Control direction is never changed.");
    m_EaseMsProperty = m_Config->GetProperty("Easing", "Ease_MS");
    m_EaseMsProperty->SetComment(
        "Time for a 90-degree visual camera sweep in milliseconds. 250 = native 360 deg/s (66 frames at 264 fps, 33 at 132 fps). The native camera followers add their own inertia.");
    m_EaseMsProperty->SetDefaultInteger(250);

    m_TASSupport.Refresh();
    ResolveNativeView();
    ReloadConfig();
}

void TASViewSwitch::OnUnload() {
    ReleaseVisualOrientation();
    m_Schedule.Reset();
    m_YawRamp.Reset(0.0f);
    m_NativeTurnActive = false;
    m_NativeTurnElapsed = 0.0f;
    m_HasLastObservedRef = false;
    m_WasTasPlaying = false;
    m_LastFrameIndex = 0;
}

void TASViewSwitch::OnModifyConfig(const char *category, const char *key, IProperty *prop) {
    (void) prop;
    if (!category || !key) {
        ReloadConfig();
        return;
    }

    const bool enabledChanged =
        std::strcmp(category, "General") == 0 && std::strcmp(key, "Enabled") == 0;
    const bool switchChanged =
        std::strcmp(category, "Switch") == 0 && IsSwitchKey(key);
    const bool easingChanged =
        std::strcmp(category, "Easing") == 0 && std::strcmp(key, "Ease_MS") == 0;

    if (!enabledChanged && !switchChanged && !easingChanged)
        return;

    ReloadConfig();
}

void TASViewSwitch::OnLoadObject(const char *filename, CKBOOL isMap, const char *masterName,
                                 CK_CLASSID filterClass, CKBOOL addToScene, CKBOOL reuseMeshes,
                                 CKBOOL reuseMaterials, CKBOOL dynamic, XObjectArray *objArray,
                                 CKObject *masterObj) {
    (void) isMap;
    (void) masterName;
    (void) filterClass;
    (void) addToScene;
    (void) reuseMeshes;
    (void) reuseMaterials;
    (void) dynamic;
    (void) objArray;
    (void) masterObj;

    if (!IsCameraNmo(filename))
        return;

    m_CamOrient = m_BML->Get3dEntityByName("Cam_Orient");
    m_CamOrientRef = m_BML->Get3dEntityByName("Cam_OrientRef");
}

void TASViewSwitch::OnProcess() {
    m_TASSupport.Refresh();
    const TASPlaybackSnapshot snapshot = m_TASSupport.Snapshot();
    const bool tasPlaying = snapshot.available && snapshot.playing;

    if (!tasPlaying) {
        m_Schedule.Reset();
        m_YawRamp.Reset(0.0f);
        ReleaseVisualOrientation();
        m_NativeTurnActive = false;
        m_NativeTurnElapsed = 0.0f;
        m_HasLastObservedRef = false;
        m_LastFrameIndex = 0;
        m_WasTasPlaying = false;
        return;
    }

    if (!m_WasTasPlaying || snapshot.frame < m_LastFrameIndex) {
        // A new playback (or a TASSupport-level restart) begins at frame 0.
        // Start from the natural view and make every switch of the new run
        // eligible again.
        m_Schedule.Reset();
        m_YawRamp.Reset(0.0f);
        ReleaseVisualOrientation();
        m_NativeTurnActive = false;
        m_NativeTurnElapsed = 0.0f;
        m_HasLastObservedRef = false;
        m_LastFrameIndex = 0;
    }

    // BML calls OnProcess after the game's camera scripts have run for this
    // tick, so an orientation written now is consumed by the camera scripts on
    // the next tick. Process events one frame early to make the visual sweep
    // begin on the configured frame, exactly like a native camera key press.
    int64_t applyFrame = snapshot.frame + 1;
    if (snapshot.length > 0)
        applyFrame = std::min(applyFrame, snapshot.length);

    const std::size_t before = m_Schedule.AppliedCount();
    m_Schedule.ApplyThrough(applyFrame);
    const std::size_t after = m_Schedule.AppliedCount();

    if (m_Enabled) {
        const auto &events = m_Schedule.Events();
        for (std::size_t i = before; i < after; ++i) {
            GetLogger()->Info("Switch #%d applied at TAS frame %lld (%+.3f deg); visual target %+.3f deg.",
                              events[i].number, static_cast<long long>(events[i].frame),
                              events[i].angleDegrees, m_Schedule.RawYawDegrees());
        }
    }

    const bool gameActive = m_BML->IsPlaying();
    if (m_Enabled) {
        const bool wasSettled = m_YawRamp.IsSettled();
        m_YawRamp.SetTarget(m_Schedule.RawYawDegrees());

        bool holdVisual = false;
        if (gameActive) {
            ResolveNativeView();
            if (m_CamOrient && m_CamOrientRef) {
                VxQuaternion currentOrientation;
                VxQuaternion currentRef;
                m_CamOrient->GetQuaternion(&currentOrientation);
                m_CamOrientRef->GetQuaternion(&currentRef);

                if (m_NativeTurnActive) {
                    m_NativeTurnElapsed += GetDeltaSeconds();
                    const bool refChanged =
                        QuaternionAngle(currentRef, m_NativeTurnStartRefOrientation) >
                        kNativeTurnOrientationEpsilon;
                    if (refChanged) {
                        GetLogger()->Info(
                            "Native camera turn finished; resuming the Mod's visual offset relative to the game's new control frame.");
                        m_NativeTurnActive = false;
                        m_NativeTurnElapsed = 0.0f;
                    } else if (m_NativeTurnElapsed > kNativeTurnTimeoutSeconds) {
                        m_NativeTurnActive = false;
                        m_NativeTurnElapsed = 0.0f;
                        GetLogger()->Warn(
                            "Timed out waiting for a native camera turn to finish; resuming the managed camera orientation.");
                    } else {
                        holdVisual = true;
                    }
                } else if (m_ControllingView && m_HasLastObservedRef &&
                           QuaternionAngle(currentOrientation, m_LastAppliedOrientation) >
                               kNativeTurnOrientationEpsilon &&
                           QuaternionAngle(currentRef, m_LastObservedRefOrientation) <=
                               kNativeTurnOrientationEpsilon) {
                    // The game rotated Cam_Orient but did not change the control
                    // frame. This is a native Shift+Left/Right camera turn. Yield
                    // Cam_Orient for its duration so the game's own animation and
                    // hand-off run unmodified; the Mod's visual offset resumes
                    // after the game has established the new control frame.
                    m_NativeTurnActive = true;
                    m_NativeTurnStartRefOrientation = currentRef;
                    m_NativeTurnElapsed = 0.0f;
                    holdVisual = true;
                    GetLogger()->Info(
                        "Native camera turn detected while a visual offset was active; yielding Cam_Orient to the game.");
                }
            }
        }

        if (gameActive && !holdVisual) {
            m_YawRamp.Advance(GetDeltaSeconds());

            const float normalizedTarget = tasview::NormalizeAngleDegrees(m_YawRamp.TargetDegrees());
            const float normalizedPosition = tasview::NormalizeAngleDegrees(m_YawRamp.PositionDegrees());
            const bool hasOffset = std::fabs(normalizedTarget) > 0.0001f ||
                                   std::fabs(normalizedPosition) > 0.0001f;
            if (hasOffset || !m_YawRamp.IsSettled())
                ApplyVisualOrientation();
            else
                ReleaseVisualOrientation();

            if (!wasSettled && m_YawRamp.IsSettled()) {
                GetLogger()->Info("Camera orientation sweep finished at %+.3f deg.",
                                  m_YawRamp.PositionDegrees());
            }

            if (m_CamOrientRef) {
                m_CamOrientRef->GetQuaternion(&m_LastObservedRefOrientation);
                m_HasLastObservedRef = true;
            }
        }
    } else {
        ReleaseVisualOrientation();
        m_YawRamp.Reset(0.0f);
        m_NativeTurnActive = false;
        m_NativeTurnElapsed = 0.0f;
        m_HasLastObservedRef = false;
    }

    m_LastFrameIndex = snapshot.frame;
    m_WasTasPlaying = true;
}

void TASViewSwitch::OnPreLoadLevel() {
    StopPlaybackState();
}

void TASViewSwitch::OnPreResetLevel() {
    StopPlaybackState();
}

void TASViewSwitch::OnPreExitLevel() {
    StopPlaybackState();
}

void TASViewSwitch::OnLevelFinish() {
    StopPlaybackState();
}

void TASViewSwitch::OnExitGame() {
    StopPlaybackState();
}

void TASViewSwitch::ReloadConfig() {
    if (!m_Config || !m_EnabledProperty || !m_CountProperty || !m_EaseMsProperty)
        return;

    if (m_EnabledProperty->GetType() != IProperty::BOOLEAN) {
        GetLogger()->Warn("General.Enabled must use cfg type B (0/1); treating it as false.");
        m_Enabled = false;
    } else {
        m_Enabled = m_EnabledProperty->GetBoolean();
    }

    int count = 0;
    if (m_CountProperty->GetType() != IProperty::INTEGER) {
        GetLogger()->Warn("Switch.Count must use cfg type I (integer); using 0.");
    } else {
        count = m_CountProperty->GetInteger();
    }
    if (count < 0) {
        GetLogger()->Warn("Switch.Count is %d; using 0.", count);
        count = 0;
    } else if (count > tasview::kMaxSwitchCount) {
        GetLogger()->Warn("Switch.Count is %d; only the first %d switches are used.",
                          count, tasview::kMaxSwitchCount);
        count = tasview::kMaxSwitchCount;
    }

    int easeMs = 250;
    if (m_EaseMsProperty->GetType() != IProperty::INTEGER) {
        GetLogger()->Warn("Easing.Ease_MS must use cfg type I (integer); using 250 ms.");
    } else {
        easeMs = m_EaseMsProperty->GetInteger();
    }
    if (easeMs < 0) {
        GetLogger()->Warn("Easing.Ease_MS is %d; using 0 (no orientation sweep).", easeMs);
        easeMs = 0;
    } else if (easeMs > 5000) {
        GetLogger()->Warn("Easing.Ease_MS is %d; using 5000 ms.", easeMs);
        easeMs = 5000;
    }

    m_EaseMs = easeMs;
    m_YawRamp.SetTurnTimeFor90(m_EaseMs);

    EnsureSwitchProperties(count);

    std::vector<tasview::RawSwitch> raw;
    raw.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        IProperty *frameProperty = m_FrameProperties[static_cast<std::size_t>(i)];
        IProperty *angleProperty = m_AngleProperties[static_cast<std::size_t>(i)];

        int64_t frame = 0;
        if (frameProperty->GetType() != IProperty::INTEGER) {
            GetLogger()->Warn("Switch.Frame_%d must use cfg type I (integer).", i + 1);
        } else {
            frame = static_cast<int64_t>(frameProperty->GetInteger());
        }

        float angle = 0.0f;
        if (angleProperty->GetType() != IProperty::FLOAT) {
            GetLogger()->Warn("Switch.Angle_%d must use cfg type F (float).", i + 1);
        } else {
            angle = angleProperty->GetFloat();
        }

        raw.push_back({i + 1, frame, angle});
    }

    tasview::ScheduleBuild build = tasview::BuildSchedule(raw);
    for (const tasview::RejectedSwitch &rejected : build.rejected) {
        GetLogger()->Warn("Switch #%d ignored: %s.", rejected.number, rejected.reason);
    }

    m_Schedule.SetEvents(std::move(build.events));
    if (m_WasTasPlaying)
        m_Schedule.RecomputeAt(m_LastFrameIndex);

    GetLogger()->Info("%d switch slot(s) configured, %d valid.", count,
                      static_cast<int>(m_Schedule.EventCount()));

    if (!m_Enabled) {
        ReleaseVisualOrientation();
        m_YawRamp.Reset(0.0f);
    }
}

void TASViewSwitch::EnsureSwitchProperties(int count) {
    const int oldCount = static_cast<int>(m_FrameProperties.size());
    if (count <= oldCount)
        return;

    m_FrameProperties.reserve(static_cast<std::size_t>(count));
    m_AngleProperties.reserve(static_cast<std::size_t>(count));

    for (int number = oldCount + 1; number <= count; ++number) {
        char key[32];
        char comment[192];

        std::snprintf(key, sizeof(key), "Frame_%d", number);
        IProperty *frameProperty = m_Config->GetProperty("Switch", key);
        std::snprintf(comment, sizeof(comment),
                      "TAS playback frame for switch %d (1-based, equals the #N shown by TASSupport).",
                      number);
        frameProperty->SetComment(comment);
        frameProperty->SetDefaultInteger(0);

        std::snprintf(key, sizeof(key), "Angle_%d", number);
        IProperty *angleProperty = m_Config->GetProperty("Switch", key);
        std::snprintf(comment, sizeof(comment),
                      "Yaw change for switch %d in degrees [-180, 180]. Positive swings the camera to the ball's right (same sign as ControlDirCamera Camera_Position_Right).",
                      number);
        angleProperty->SetComment(comment);
        angleProperty->SetDefaultFloat(0.0f);

        m_FrameProperties.push_back(frameProperty);
        m_AngleProperties.push_back(angleProperty);
    }
}

void TASViewSwitch::ResolveNativeView() {
    if (!m_CamOrient)
        m_CamOrient = m_BML->Get3dEntityByName("Cam_Orient");
    if (!m_CamOrientRef)
        m_CamOrientRef = m_BML->Get3dEntityByName("Cam_OrientRef");
}

void TASViewSwitch::ApplyVisualOrientation() {
    ResolveNativeView();
    if (!m_CamOrient || !m_CamOrientRef)
        return;

    VxVector direction;
    VxVector up;
    VxVector right;
    m_CamOrientRef->GetOrientation(&direction, &up, &right);

    const float radians = m_YawRamp.PositionDegrees() * (tasview::kPi / 180.0f);
    const VxVector newDirection = tasview::RotateYawRight(direction, radians);
    const VxVector newUp = tasview::RotateYawRight(up, radians);
    const VxVector newRight = tasview::RotateYawRight(right, radians);

    // Only the visual orientation basis is written. Cam_OrientRef, which the
    // ball control uses for its force direction, is never modified.
    m_CamOrient->SetOrientation(&newDirection, &newUp, &newRight);
    m_ControllingView = true;
    m_CamOrient->GetQuaternion(&m_LastAppliedOrientation);
    m_CamOrientRef->GetQuaternion(&m_LastObservedRefOrientation);
    m_HasLastObservedRef = true;
}

void TASViewSwitch::ReleaseVisualOrientation() {
    if (m_ControllingView && m_CamOrient && m_CamOrientRef) {
        VxVector direction;
        VxVector up;
        VxVector right;
        m_CamOrientRef->GetOrientation(&direction, &up, &right);
        m_CamOrient->SetOrientation(&direction, &up, &right);
    }
    m_ControllingView = false;
}

void TASViewSwitch::StopPlaybackState() {
    ReleaseVisualOrientation();
    m_Schedule.Reset();
    m_YawRamp.Reset(0.0f);
    m_NativeTurnActive = false;
    m_NativeTurnElapsed = 0.0f;
    m_HasLastObservedRef = false;
    m_WasTasPlaying = false;
    m_LastFrameIndex = 0;
    m_CamOrient = nullptr;
    m_CamOrientRef = nullptr;
}

float TASViewSwitch::GetDeltaSeconds() const {
    if (!m_BML)
        return 0.0f;
    CKTimeManager *timeManager = m_BML->GetTimeManager();
    if (!timeManager)
        return 0.0f;

    const float deltaMs = timeManager->GetLastDeltaTime();
    if (!std::isfinite(deltaMs) || deltaMs <= 0.0f)
        return 0.0f;
    return std::min(deltaMs * 0.001f, 1.0f);
}

bool TASViewSwitch::IsCameraNmo(const char *filename) {
    return EqualsNoCase(filename, "3D Entities\\Camera.nmo") ||
           EqualsNoCase(filename, "3D Entities/Camera.nmo");
}
