#pragma once

#include <BML/BMLAll.h>

#include <cstdint>
#include <string>
#include <vector>

#include "SwitchSchedule.h"
#include "TASSupportBridge.h"
#include "YawRamp.h"

MOD_EXPORT IMod *BMLEntry(IBML *bml);
MOD_EXPORT void BMLExit(IMod *mod);

class TASViewSwitch final : public IMod {
public:
    explicit TASViewSwitch(IBML *bml) : IMod(bml) {}

    const char *GetID() override { return "TASViewSwitch"; }
    const char *GetVersion() override { return "1.2.1"; }
    const char *GetName() override { return "TAS View Switch"; }
    const char *GetAuthor() override { return "yysyy"; }
    const char *GetDescription() override {
        return "Frame-scheduled native camera turns for TAS playback. Controls keep their natural direction.";
    }
    DECLARE_BML_VERSION;

    void OnLoad() override;
    void OnUnload() override;
    void OnModifyConfig(const char *category, const char *key, IProperty *prop) override;
    void OnLoadObject(const char *filename, CKBOOL isMap, const char *masterName, CK_CLASSID filterClass,
                      CKBOOL addToScene, CKBOOL reuseMeshes, CKBOOL reuseMaterials, CKBOOL dynamic,
                      XObjectArray *objArray, CKObject *masterObj) override;
    void OnProcess() override;

    void OnPreLoadLevel() override;
    void OnPreResetLevel() override;
    void OnPreExitLevel() override;
    void OnLevelFinish() override;
    void OnExitGame() override;

private:
    void ReloadConfig();
    void EnsureSwitchProperties(int count);
    void ResolveNativeView();
    float GetDeltaSeconds() const;
    void ApplyVisualOrientation();
    void ReleaseVisualOrientation();
    void StopPlaybackState();

    static bool IsCameraNmo(const char *filename);

    IConfig *m_Config = nullptr;
    IProperty *m_EnabledProperty = nullptr;
    IProperty *m_CountProperty = nullptr;
    IProperty *m_EaseMsProperty = nullptr;
    std::vector<IProperty *> m_FrameProperties;
    std::vector<IProperty *> m_AngleProperties;

    TASSupportBridge m_TASSupport;
    bool m_Enabled = true;
    tasview::Schedule m_Schedule;
    tasview::YawRamp m_YawRamp;
    int m_EaseMs = 250;

    CK3dEntity *m_CamOrient = nullptr;
    CK3dEntity *m_CamOrientRef = nullptr;
    bool m_ControllingView = false;
    VxQuaternion m_LastAppliedOrientation;
    VxQuaternion m_LastObservedRefOrientation;
    bool m_HasLastObservedRef = false;

    // A native Shift+Left/Right turn animates Cam_Orient from the control
    // orientation and finally updates Cam_OrientRef. If the Mod is holding a
    // visual offset at that moment, writing Cam_Orient would feed that offset
    // into the game's hand-off. During such a turn the Mod yields Cam_Orient
    // to the game and resumes its visual offset relative to the new control
    // orientation after Cam_OrientRef has been updated. This only suspends the
    // Mod's visual offset during the game's native turn; the Mod does not write
    // Cam_OrientRef.
    bool m_NativeTurnActive = false;
    VxQuaternion m_NativeTurnStartRefOrientation;
    float m_NativeTurnElapsed = 0.0f;

    bool m_WasTasPlaying = false;
    int64_t m_LastFrameIndex = 0;
};
