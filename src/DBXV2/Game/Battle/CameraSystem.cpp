#include "Game/Battle/CameraSystem.h"
#include "Game/Battle/CameraDefault.h"
#include "Game/Battle/CameraEvent.h"
#include "Game/Battle/CameraLocal.h"
#include "Game/Battle/CameraMotion.h"
#include "Game/Battle/CameraScouter.h"
#include "Game/Battle/CameraSsp.h"
#include "Game/Battle/TtlBattleCamera.h"
#include "Game/Battle/TtlMenuCamera.h"
#include "Game/Common/ScrFade.h"
#include "XG/Heap.h"
#include <string.h>

extern XG::Game::Common::ScrFade* g_141568230;

namespace XG { namespace Game { namespace Battle {

// Partial views of other classes; names are GUESSES.
class CameraPhoto : public CameraBase {
public:
    CameraPhoto(Mob* mob, int arg);                       // 0x14079d5a0
    void SetCenter(const Eva::EmVector& center);          // 0x14079f440

    unsigned char m_unknown3a0[0x660 - 0x3a0];
};
struct CameraStageArea {
    unsigned char unk000[0x928];
    int m_stage928;
};
struct CameraSystemBattle {
    unsigned char unk0000[0x4a68];
    CameraStageArea* m_area4a68;
};
struct CameraStageName {
    const char* m_dir00;
    const char* m_code08;
    unsigned char unk10[0x18];
};
extern CameraStageName g_140fa74b0[];  // the stage table

// Another view that replaces the one shown, while it runs.
struct CameraViewProvider {
    Eva::EmCamera* GetCamera();  // 0x140376380
};
struct CameraViewLink {
    unsigned char unk00[0x88];
    CameraViewProvider* m_provider88;
};
struct CameraViewOverride {
    unsigned char unk00[0x18];
    CameraViewLink* m_link18;

    int IsActive();  // 0x1400431a0
    CameraViewProvider* GetProvider() { return m_link18 ? m_link18->m_provider88 : nullptr; }
};
extern CameraViewOverride* g_1415681e0;

Eva::AnimationSequencer* MobGetSequencer(Mob* mob, int kind);  // 0x1400c8460
int MobGetViewKind(Mob* mob);                                  // 0x1400c8360

// Options of the player (GUESS).
int IsInputFlippedX();    // 0x140859810
int IsInputFlippedY();    // 0x140859a30
int GetInputRateIndex();  // 0x140856590

static const float kFrame = 1.0f / 60.0f;
static const int kLastStage = 72;

static inline const char* GetStageCode(int stage) {
    return g_140fa74b0[stage].m_code08;
}

CameraSystem::CameraSystem()
    : m_camera00(nullptr), m_lastCamera08(nullptr), m_current10(nullptr), m_last18(nullptr), m_return20(nullptr),
      m_flipX28(0), m_flipY2c(0), m_blend80(0), m_blendStep84(0), m_skipBlend88(0), m_subject90(nullptr),
      m_value98(0), m_value9c(0), m_viewOffsetXa0(0.0f), m_viewOffsetYa4(0.0f), m_flagsa8(0) {
    memset(m_cameras30, 0, sizeof(m_cameras30));
    m_centerac.duration = 0.0f;
    m_centerac.rest = 0.0f;
    m_centerac.delay = 0.0f;
    m_leaveb8.duration = 0.0f;
    m_leaveb8.rest = 0.0f;
    m_leaveb8.delay = 0.0f;
    m_leaveInterestc4.duration = 0.0f;
    m_leaveInterestc4.rest = 0.0f;
    m_leaveInterestc4.delay = 0.0f;
    m_view100.Reset();
}

CameraSystem::~CameraSystem() {
    Release();
}

void CameraSystem::AddFlags(unsigned int flags, float time, float delay) {
    m_flagsa8 |= flags;
    switch (flags) {
    case FLAG_FOLLOW_CENTER:
        m_centerac.Start(time, delay);
        break;
    case FLAG_LEAVE_DEFAULT:
        m_leaveb8.Start(time, delay);
        if (m_cameras30[INDEX_DEFAULT]) m_cameras30[INDEX_DEFAULT]->vf01();
        break;
    case FLAG_LEAVE_INTEREST:
        m_leaveInterestc4.Start(time, delay);
        break;
    }
    if (flags & FLAG_KEEP_TRACKS) {
        const int index = GetIndex(m_current10);
        if (index >= INDEX_DEFAULT && index <= INDEX_SCOUTER) RemoveFlags(FLAG_KEEP_TRACKS);
    }
}

void CameraSystem::SetScouterFilterFlag(int flag) {
    CameraScouter* scouter = static_cast<CameraScouter*>(m_cameras30[INDEX_SCOUTER]);
    if (scouter) scouter->SetFilterFlag(flag);
}

void CameraSystem::Calculate() { m_camera00->Calculate(); }

void CameraSystem::Play(const MobCameraItem* item, Mob* mob) {
    if (!item || !m_current10) return;
    if (item->flags4a & 0x800) return;
    MonitorLock lock(m_monitord0);
    switch (item->kind08) {
    case 0: case 1: case 2: case 7: case 12: case 14: case 15:
    case 17: case 18: case 19: case 20: case 21: case 22: case 23: case 24: case 25: case 26:
        m_current10->vf04(8, -1.0f, 0, nullptr, nullptr);
        m_current10->vf04(13, -1.0f, 0, nullptr, nullptr);
        m_current10->vf04(item->kind08, -1.0f, 0, nullptr, nullptr);
        if (item->flags4a & 0x80) m_current10->vf19();
        break;
    case 3: case 4: case 16:
        if (mob) {
            CameraMotion* motion = static_cast<CameraMotion*>(m_cameras30[INDEX_MOTION]);
            if (motion && ((item->flags4a & 4) || motion->m_subject3c0 == mob)) motion->Change(-1, 0.0f, 0);
        }
        break;
    case 5: case 6: case 8: case 9: case 10: case 11: case 13:
        break;
    }
}

void CameraSystem::StopActions() {
    if (m_current10) m_current10->vf05(1);
    if (m_cameras30[INDEX_MOTION]) m_cameras30[INDEX_MOTION]->vf01();
}

void CameraSystem::StopWatching() {
    if (!m_current10) return;
    m_current10->vf04(26, -1.0f, 0, nullptr, nullptr);
    CameraDefault* camera = static_cast<CameraDefault*>(m_cameras30[INDEX_DEFAULT]);
    if (camera) {
        camera->SetSubject(m_subject90);
        camera->SnapRates(0);
    }
}

void CameraSystem::SetCamera(int index, CameraFixed blend) {
    if (index < 0 || index > INDEX_PHOTO) return;
    if (index == INDEX_SSP) m_return20 = m_current10;
    BlendTo(m_cameras30[index], blend);
}

void CameraSystem::SetSubject(Mob* mob) {
    CameraScouter* scouter = static_cast<CameraScouter*>(m_cameras30[INDEX_SCOUTER]);
    if (scouter) scouter->SetSubject(mob);
    CameraDefault* camera = static_cast<CameraDefault*>(m_cameras30[INDEX_DEFAULT]);
    if (camera) camera->SetSubject(mob);
    CameraMotion* motion = static_cast<CameraMotion*>(m_cameras30[INDEX_MOTION]);
    if (motion) motion->SetSubject(mob);
    CameraLocal* local = static_cast<CameraLocal*>(m_cameras30[INDEX_LOCAL]);
    if (local) local->SetSubject(mob);
    m_subject90 = mob;
}

void CameraSystem::RemoveFlags(unsigned int flags) {
    if (flags == 0xffffffff) {
        m_flagsa8 = 1;
    } else if (m_flagsa8 & flags) {
        m_flagsa8 ^= flags;
    }
}

void CameraSystem::Release() {
    m_current10 = nullptr;
    m_last18 = nullptr;
    m_return20 = nullptr;
    for (int i = 0; i < CameraManager::kCameraCount; ++i) delete m_cameras30[i];
    memset(m_cameras30, 0, sizeof(m_cameras30));
    Battle::Release(m_camera00);
    Battle::Release(m_lastCamera08);
}

float CameraSystem::GetBlend() const { return m_blend80.ToFloat(); }

Eva::EmCamera* CameraSystem::GetCamera() {
    if (g_1415681e0->IsActive()) {
        CameraViewProvider* provider = g_1415681e0->GetProvider();
        return provider ? provider->GetCamera() : m_camera00;
    }
    return m_camera00;
}

void CameraSystem::GetDefaultVector030(Eva::EmVector* out) const {
    if (m_cameras30[INDEX_DEFAULT]) m_cameras30[INDEX_DEFAULT]->GetVector030(out);
}

Mob* CameraSystem::GetTarget() const {
    if (!m_subject90 || !m_current10) return nullptr;
    return reinterpret_cast<Mob*>(View(m_subject90)->GetTarget());
}

int CameraSystem::GetIndex(const CameraBase* camera) const {
    if (!camera) camera = m_current10;
    for (int i = 0; i < CameraManager::kCameraCount; ++i) {
        if (camera == m_cameras30[i]) return i;
    }
    return -1;
}

__forceinline void CameraSystem::SetClip() {
    float nearClip = 0.0f;
    float farClip = 0.0f;
    float fovY = 0.0f;
    if (g_1415681c0) {
        nearClip = g_1415681c0->m_nearClip3954;
        farClip = g_1415681c0->m_farClip3958;
        fovY = g_1415681c0->m_fovY395c;
    } else if (g_14157f588) {
        CameraClipSettings* clip = g_14157f588->GetClip();
        nearClip = clip->nearClip80;
        farClip = clip->farClip84;
        fovY = clip->fovY88;
    }
    if (farClip > 0.0f && g_1415681c0) {
        CameraStageArea* area = reinterpret_cast<CameraSystemBattle*>(g_1415681c0)->m_area4a68;
        if (area && area->m_stage928 >= 0 && area->m_stage928 <= kLastStage) {
            // The lobbies and the last battles need to show more.
            const char* code = GetStageCode(area->m_stage928);
            if (strncmp(code, "NLBY", 4) == 0 || strncmp(code, "FLBY", 4) == 0 || strncmp(code, "BFlbn", 5) == 0 ||
                strncmp(code, "BFlbh", 5) == 0) {
                farClip = 80000.0f;
            }
        }
    }
    m_camera00->SetNearClip(nearClip);
    m_camera00->SetFarClip(farClip);
    m_camera00->SetFovY(fovY);
}

__forceinline void CameraSystem::SetInputDirection() {
    Eva::EmVector rate = Eva::EmMathConst::vOne;
    if (IsInputFlippedY()) rate.y *= -1.0f;
    if (IsInputFlippedX()) rate.x *= -1.0f;
    if (m_flipX28) rate.x *= -1.0f;
    if (m_flipY2c) rate.y *= -1.0f;
    CameraScouter* scouter = static_cast<CameraScouter*>(m_cameras30[INDEX_SCOUTER]);
    if (scouter) scouter->m_stickRate410 = rate;
    CameraDefault* camera = static_cast<CameraDefault*>(m_cameras30[INDEX_DEFAULT]);
    if (camera) camera->m_stickRate460 = rate;
}

__forceinline void CameraSystem::SetInputRate() {
    const float defaultRates[] = {0.2f, 0.4f, 0.6f, 0.8f, 1.0f, 1.2f, 1.4f, 1.8f, 2.0f, 2.2f};
    const float localRates[] = {0.2f, 0.4f, 0.6f, 0.8f, 1.0f, 1.2f, 1.4f, 1.8f, 2.0f, 2.2f};
    const float scouterRates[] = {0.2f, 0.4f, 0.6f, 0.8f, 1.0f, 1.2f, 1.4f, 1.8f, 2.0f, 2.2f};
    const int index = GetInputRateIndex();
    CameraScouter* scouter = static_cast<CameraScouter*>(m_cameras30[INDEX_SCOUTER]);
    if (scouter) scouter->m_inputRate428 = scouterRates[index];
    CameraLocal* local = static_cast<CameraLocal*>(m_cameras30[INDEX_LOCAL]);
    if (local) local->m_inputRate490 = localRates[index];
    CameraDefault* camera = static_cast<CameraDefault*>(m_cameras30[INDEX_DEFAULT]);
    if (camera) camera->m_inputRate4a4 = defaultRates[index];
}

void CameraSystem::Init(const CameraManager::InitParam* param) {
    Release();
    CameraDefault* camera = XG_NEW CameraDefault();
    camera->SetSubject(param->m_mob08);
    m_cameras30[INDEX_DEFAULT] = camera;
    CameraScouter* scouter = XG_NEW CameraScouter();
    scouter->SetSubject(param->m_mob08);
    m_cameras30[INDEX_SCOUTER] = scouter;
    CameraMotion* motion = XG_NEW CameraMotion();
    motion->SetSubject(param->m_mob08);
    m_cameras30[INDEX_MOTION] = motion;
    m_cameras30[INDEX_SSP] = XG_NEW CameraSsp();
    m_cameras30[INDEX_EVENT] = XG_NEW CameraEvent();
    CameraLocal* local = XG_NEW CameraLocal();
    local->SetSubject(param->m_mob08);
    m_cameras30[INDEX_LOCAL] = local;
    m_cameras30[INDEX_PHOTO] = XG_NEW CameraPhoto(param->m_mob08, 0);
    TtlBattleCamera* battle = XG_NEW TtlBattleCamera(param->m_mob08);
    battle->vf03(0);
    battle->m_provider3a0 = nullptr;
    m_cameras30[INDEX_TTL_BATTLE] = battle;
    TtlBattleCamera* battle2 = XG_NEW TtlBattleCamera(param->m_mob08);
    battle2->vf03(0);
    battle2->m_provider3a0 = nullptr;
    m_cameras30[INDEX_TTL_BATTLE2] = battle2;
    TtlMenuCamera* menu = XG_NEW TtlMenuCamera();
    menu->SetSubject(param->m_mob08);
    m_cameras30[INDEX_TTL_MENU] = menu;

    {
        int owner = 1;
        m_camera00 = Eva::EmCamera::Instantiate(nullptr, -1, nullptr, &owner);
        m_lastCamera08 = Eva::EmCamera::Instantiate(nullptr, -1, nullptr, &owner);
    }
    SetClip();

    m_subject90 = param->m_mob08;
    m_current10 = m_cameras30[INDEX_DEFAULT];
    m_last18 = m_current10;
    m_return20 = m_current10;
    m_flagsa8 = param->m_flags04;
    m_flipX28 = param->m_flip10 & 1;
    m_flipY2c = param->m_flip10 & 2;
    m_viewOffsetXa0 = 0.0f;
    m_viewOffsetYa4 = 0.0f;
    SetInputDirection();
    SetInputRate();
    SetCamera(param->m_camera00, CameraFixed(0));
}

int CameraSystem::IsPlaying(int kind) const { 
    if (!m_current10) return 0;
    return m_current10->IsEffectRunning(kind);
}

int CameraSystem::IsFlag10() const { return (m_flagsa8 & FLAG_10) != 0; }

int CameraSystem::IsSet(unsigned int flags) const { return m_flagsa8 & flags; }

int CameraSystem::GetValue9c() const { return m_value9c; }

inline unsigned __int64 CameraSystem::GetPad() const {
    return m_subject90 ? View(m_subject90)->m_command4e8->m_padD48 : 0;
}

void CameraSystem::Snap() {
    if (!m_current10) return;
    CopyCamera(m_camera00, m_lastCamera08);
    m_current10->vf03(GetPad());
    m_camera00->Interpolate(m_current10->vf24(), 1.0f);
}

void CameraSystem::UpdatePhoto(float dt) {
    const unsigned __int64 pad = GetPad();
    if (!m_current10) return;
    if (GetIndex(m_current10) != INDEX_PHOTO) return;
    m_current10->vf02(dt, pad, nullptr);
    if (!m_current10) return;
    Eva::EmCamera* camera = m_current10->vf24();
    if (!camera) return;
    m_camera00->Interpolate(camera, 1.0f);
    m_camera00->Calculate();
}

void CameraSystem::WatchMob(int player) {
    if (!m_current10 || player == View(m_subject90)->m_index44) return;
    if (GetIndex(nullptr) != INDEX_DEFAULT) return;
    if (IsPlaying(26)) return;
    Mob* mob = g_1415681c0->GetMob(player);
    if (!mob) return;
    CameraDefault* camera = static_cast<CameraDefault*>(m_cameras30[INDEX_DEFAULT]);
    if (camera) {
        camera->SetSubject(mob);
        camera->SnapRates(0);
    }
    m_current10->m_mobIndex2f4 = View(m_subject90)->m_index44;
    Shake(26, 1.0f);
}

void CameraSystem::SetLinkedMob(int player) {
    if (!m_current10 || player == View(m_subject90)->m_index44) return;
    m_current10->m_mobIndex2f4 = player;
    Shake(26, 1.0f);
}

void CameraSystem::Reset() {
    ClearViewOffset();
    m_current10->vf19();
    m_current10->vf01();
}

void CameraSystem::ResetCamera() { m_current10->vf19(); }

void CameraSystem::SetView(const Eva::EmCamera* camera) {
    for (int i = 0; i < CameraManager::kCameraCount; ++i) {
        Eva::EmCamera* to = m_cameras30[i]->vf24();
        to->SetPosition(camera->GetPosition());
        to->SetInterest(camera->GetInterest());
        to->SetUpVector(camera->GetUpVector());
        to->SetFovY(camera->GetFovY());
        to->SetRoll(camera->GetRoll());
        to->SetAspect(camera->GetAspect());
        to->SetNearClip(camera->GetNearClip());
        to->SetFarClip(camera->GetFarClip());
    }
    m_camera00->SetPosition(camera->GetPosition());
    m_camera00->SetInterest(camera->GetInterest());
    m_camera00->SetUpVector(camera->GetUpVector());
    m_camera00->SetFovY(camera->GetFovY());
    m_camera00->SetRoll(camera->GetRoll());
    m_camera00->SetAspect(camera->GetAspect());
    m_camera00->SetNearClip(camera->GetNearClip());
    m_camera00->SetFarClip(camera->GetFarClip());
}

void CameraSystem::ClearViewOffset() {
    m_viewOffsetXa0 = 0.0f;
    m_viewOffsetYa4 = 0.0f;
    RemoveFlags(FLAG_VIEW_OFFSET);
}

void CameraSystem::BlendTo(CameraBase* camera, CameraFixed blend) {
    if (m_current10 == camera) return;
    if (m_subject90 && GetIndex(camera) == INDEX_MOTION && CameraManager::GetInstancePtr()) {
        const CameraMotion* motion = static_cast<CameraMotion*>(camera);
        if (motion->m_hasHitParam464 &&
            CameraManager::GetInstancePtr()->IsIgnored(View(m_subject90)->m_index44, motion->m_hitParam468)) {
            return;
        }
    }
    if (m_flagsa8 & FLAG_KEEP_TRACKS) {
        const unsigned int from = GetIndex(nullptr);
        const unsigned int to = GetIndex(camera);
        if (from > INDEX_SCOUTER) {
            if (to >= INDEX_MOTION && to <= INDEX_EVENT) return;
            if (from == INDEX_MOTION && m_current10->vf25()) return;
            m_current10->vf19();
            camera->vf19();
            RemoveFlags(FLAG_KEEP_TRACKS);
        } else {
            if (to <= INDEX_SCOUTER) return;
            RemoveFlags(FLAG_KEEP_TRACKS);
        }
    }
    if (IsPlaying(26)) {
        CameraDefault* normal = static_cast<CameraDefault*>(m_cameras30[INDEX_DEFAULT]);
        if (normal) {
            normal->SetSubject(m_subject90);
            normal->vf03(0);
        }
        Shake(26, -1.0f);
    }
    if (m_flagsa8 & (FLAG_CUT | FLAG_CUT_ONCE)) {
        blend = CameraFixed(0);
        RemoveFlags(FLAG_CUT_ONCE);
    }
    if (GetIndex(m_current10) == INDEX_MOTION) {
        camera->vf26(m_current10->vf27());
        RemoveFlags(FLAG_10);
    }
    if (GetIndex(camera) == INDEX_PHOTO) {
        CameraPhoto* photo = static_cast<CameraPhoto*>(m_cameras30[INDEX_PHOTO]);
        if (photo) {
            photo->vf01();
            CopyCamera(m_current10->vf24(), photo->vf24());
            if (m_subject90) {
                Eva::EmVector center = m_subject90->GetPos();
                center.y += 1.0f;
                photo->SetCenter(center);
            } else {
                photo->SetCenter(m_current10->vf24()->GetPosition());
            }
        }
    }
    if (GetIndex(m_current10) == INDEX_PHOTO && GetIndex(camera) == INDEX_MOTION) return;

    if (m_current10) m_current10->vf05(1);
    m_last18 = m_current10;
    m_current10 = camera;
    if (m_flagsa8 & FLAG_SKIP_BLEND) {
        RemoveFlags(FLAG_SKIP_BLEND);
        m_skipBlend88 = 1;
    }
    RemoveFlags(FLAG_18);
    if (blend.value > 0) {
        m_value98 = 1;
        m_blend80 = CameraFixed(0x10000);
        m_blendStep84 = CameraFixed(static_cast<int>(0x100000000LL / blend.value));
        if (m_flagsa8 & FLAG_RESTART) {
            camera->vf01();
            RemoveFlags(FLAG_RESTART);
        } else {
            Eva::EmCamera* view = m_last18->vf24();
            m_current10->vf22(&view->GetPosition(), &view->GetInterest());
            CameraBase* last = m_last18;
            Eva::EmCamera* lastView = last->vf24();
            if (m_flagsa8 & FLAG_KEEP_VIEW) {
                CameraDefault* normal = static_cast<CameraDefault*>(m_cameras30[INDEX_DEFAULT]);
                if (normal) normal->LookFromTo(&lastView->GetPosition(), &lastView->GetInterest());
                RemoveFlags(FLAG_KEEP_VIEW);
            }
            if (m_flagsa8 & FLAG_KEEP_SIDE) {
                CameraDefault* normal = static_cast<CameraDefault*>(m_cameras30[INDEX_DEFAULT]);
                if (normal) {
                    normal->LookFromTo(&lastView->GetPosition(), &lastView->GetInterest());
                    normal->TakeSideOf(last);
                    lastView->SetUpVector(normal->vf24()->GetUpVector());
                }
                RemoveFlags(FLAG_KEEP_SIDE);
            }
        }
    } else {
        m_blend80 = CameraFixed(0);
        m_blendStep84 = CameraFixed(0);
        m_skipBlend88 = 0;
        if (GetIndex(m_current10) == INDEX_SCOUTER) {
            Eva::EmCamera* view = m_last18->vf24();
            m_current10->vf22(&view->GetPosition(), &view->GetInterest());
        }
    }
    m_current10->vf26(m_last18->vf27());
}

void CameraSystem::UpdateInputDirection() { SetInputDirection(); }

void CameraSystem::SetLocalTarget(const void* target) {
    CameraLocal* local = static_cast<CameraLocal*>(m_cameras30[INDEX_LOCAL]);
    if (local) local->SetTarget(target);
}

void CameraSystem::SetDefaultTurn(const Eva::EmVector* goal) {
    CameraDefault* camera = static_cast<CameraDefault*>(m_cameras30[INDEX_DEFAULT]);
    if (camera) camera->SetTurnGoal(goal);
}

void CameraSystem::ResetDefault() {
    if (m_cameras30[INDEX_DEFAULT]) m_cameras30[INDEX_DEFAULT]->vf01();
}

void CameraSystem::SetScouterFilter(int filter) {
    CameraScouter* scouter = static_cast<CameraScouter*>(m_cameras30[INDEX_SCOUTER]);
    if (scouter) scouter->SetFilter(filter);
}

void CameraSystem::SetViewOffset(float x, float y) {
    m_viewOffsetXa0 = x;
    m_viewOffsetYa4 = y;
    m_flagsa8 |= FLAG_VIEW_OFFSET;
}

void CameraSystem::UpdateInputRate() { SetInputRate(); }

void CameraSystem::UpdateClip() { SetClip(); }

void CameraSystem::Shake(int kind, float time) {
    if (m_current10) m_current10->vf04(kind, time, 0, nullptr, nullptr);
}

// A camera action of a move starts.
void CameraSystem::StartEvent(const CameraEffectParam* param, Mob* mob, Mob* other, int blendFrames,
                              const void* actionParam, void* arg6, CameraMobBody* body,
                              Eva::AnimationSequencer* animation, MobAction* action) {
    if (!param || !m_current10) return;
    MonitorLock lock(m_monitord0);
    if (param->flags4a & 0x40) {
        CameraMobView* target = View(mob)->GetTarget();
        if (target && target->m_comboCount1e8c < 10) return;
    }
    if (param->flags4a & 0x200) m_flagsa8 |= FLAG_CUT_ONCE;
    if (param->flags4a & 0x2000) m_flagsa8 |= FLAG_SKIP_BLEND;
    if (param->flags4a & 0x8000) m_flagsa8 |= FLAG_18;
    if (m_flagsa8 & FLAG_KEEP_TRACKS) {
        const int index = GetIndex(nullptr);
        if (index >= INDEX_MOTION && index <= INDEX_EVENT) return;
        RemoveFlags(FLAG_KEEP_TRACKS);
    }
    if (GetIndex(m_current10) == INDEX_LOCAL) {
        CameraLocal* local = static_cast<CameraLocal*>(m_cameras30[INDEX_LOCAL]);
        if (!local) return;
        switch (param->kind08) {
        case 0: case 1: case 2: case 14: case 15: case 21: case 22: case 23: {
            const float time = (param->frames02 + 1) * kFrame;
            local->ShakePad(mob, param->kind08, time, param->flags4a);
            local->ShakePad(other, param->kind08, time, param->flags4a);
            break;
        }
        }
        return;
    }
    float time;
    switch (param->kind08) {
    case 0: case 1: case 2: case 6: case 7: case 8: case 10: case 12: case 13: case 14: case 15:
    case 17: case 18: case 19: case 20: case 21: case 22: case 23: case 24: case 25:
        if (!(param->flags4a & 1) && mob != m_subject90 &&
            !(CameraManager::GetInstancePtr() && param->kind08 == 7)) {
            break;
        }
        if (param->kind08 == 7 && m_view100.IsRunning()) {
            m_value98 = 0;
            m_blend80 = CameraFixed(0);
            m_blendStep84 = CameraFixed(0);
            m_skipBlend88 = 0;
        }
        time = (param->frames02 + 1) * kFrame;
        m_current10->vf04(param->kind08, time, param->flags4a,
                          static_cast<const CameraActionParam*>(actionParam), &m_view100);
        break;
    case 26:
        if (m_current10->IsEffectRunning(25)) m_current10->vf05(m_current10->m_tracksEnabled0cc);
        break;
    case 5:
        m_flagsa8 |= FLAG_KEEP_SIDE;
        // falls through
    case 4:
        m_flagsa8 |= FLAG_10;
        // falls through
    case 3: case 9: case 16:
        if (mob) {
            CameraMotion* motion = static_cast<CameraMotion*>(m_cameras30[INDEX_MOTION]);
            if (!motion) break;
            CameraFixed blend(mob != m_subject90 ? 15 << 16 : 0);
            Mob* center = mob;
            if (other) {
                blend = CameraFixed(other != m_subject90 ? 15 << 16 : 0);
                center = other;
            }
            if (param->flags4a & 0x400) blend = CameraFixed(15 << 16);
            int cut = 0;
            if ((m_flagsa8 & FLAG_ONLY_SUBJECT) && !(param->flags4a & 1) && mob != m_subject90) {
                blend = CameraFixed(0);
                cut = 1;
            }
            if (!animation) animation = MobGetSequencer(mob, param->kind08);
            if (!animation) break;
            const unsigned short start = param->startFrame00;
            const unsigned short end = start + param->frames02;
            motion->SetHitParam(static_cast<const CameraHitParam*>(actionParam));
            motion->Start(animation, center, param->bone0a, start, end, body, action);
            motion->Change(param->animation0c, param->frame0e, param->flags4a);
            BlendTo(motion, blend);
            if (cut) m_flagsa8 |= FLAG_CUT_ONCE;
            if (param->flags4a & 0x100) {
                m_current10->vf19();
                m_current10->vf18(param, blendFrames);
                AddFlags(FLAG_KEEP_TRACKS, 0.0f, 0.0f);
            }
        }
        break;
    case 11:
        if (m_current10->IsEffectRunning(25)) {
            CameraBase* current = m_current10;
            if (current->IsEffectRunning(25) && current->m_actionEndless31c) m_current10->vf05(m_current10->m_tracksEnabled0cc);
        }
        break;
    }
    if (!(m_flagsa8 & FLAG_KEEP_TRACKS)) m_current10->vf18(param, blendFrames);
}

static inline float Blend(float a, float b, CameraFixed t) { return (b - a) * t.ToFloat() + a; }

void CameraSystem::Update(float dt) {
    if ((m_flagsa8 & FLAG_STOP) || !m_current10) return;
    CopyCamera(m_camera00, m_lastCamera08);
    const unsigned __int64 input = GetPad();
    unsigned __int64 pad = (m_flagsa8 & FLAG_NO_PAD) ? 0 : input;
    if (m_subject90 && !(~(View(m_subject90)->m_flags78 >> 4) & 1) && g_141568230->IsDrawable()) pad = 0;
    if (m_value98) pad = 0;
    m_current10->m_word310 = GetBlend() != 0.0f;
    m_value9c = m_current10->vf27();
    m_current10->vf02(dt, pad, &m_view100);
    if (!m_current10->vf25()) {
        m_return20->vf26(m_current10->vf27());
        BlendTo(m_return20, CameraFixed(15 << 16));
        m_return20 = m_cameras30[INDEX_DEFAULT];
        RemoveFlags(FLAG_KEEP_TRACKS);
        RemoveFlags(FLAG_FOLLOW_CENTER);
        RemoveFlags(FLAG_LEAVE_DEFAULT);
        RemoveFlags(FLAG_10);
        if (m_last18 == m_cameras30[INDEX_MOTION] && m_current10 == m_cameras30[INDEX_DEFAULT] && m_last18->vf28()) {
            m_current10->vf29(m_last18);
        }
    }
    if (m_skipBlend88) {
        m_skipBlend88 = 0;
    } else {
        Eva::EmCamera* camera = m_current10->vf24();
        Eva::EmCamera* last = m_last18->vf24();
        m_camera00->Interpolate(camera, last, GetBlend());
        m_camera00->SetAspect(Blend(camera->GetAspect(), last->GetAspect(), m_blend80));
        m_blend80.value -= m_blendStep84.value;
        if (m_blend80.value <= 0) {
            m_value98 = 0;
            m_blend80 = CameraFixed(0);
        }
    }
    AddViews(dt);
    m_view100.Update(dt);
}

void CameraSystem::CopyCamera(const Eva::EmCamera* from, Eva::EmCamera* to) {
    to->SetPosition(from->GetPosition());
    to->SetInterest(from->GetInterest());
    to->SetUpVector(from->GetUpVector());
    to->SetFovY(from->GetFovY());
    to->SetRoll(from->GetRoll());
    to->SetAspect(from->GetAspect());
    to->SetNearClip(from->GetNearClip());
    to->SetFarClip(from->GetFarClip());
    to->Calculate();
}

static inline void SetPoint(Eva::EmVector* out, const Eva::EmVector& v) {
    out->x = v.x;
    out->y = v.y;
    out->z = v.z;
    out->w = 1.0f;
}

// Moves the camera to the side and up without a turn.
static __forceinline void MoveCamera(Eva::EmCamera* camera, float x, float y) {
    if (!camera) return;
    Eva::EmVector position = camera->GetPosition();
    Eva::EmVector interest = camera->GetInterest();
    Eva::EmVector direction = Sub(interest, position);
    Normalize(&direction);
    const Eva::EmVector down = Negate(Eva::EmMathConst::vY);
    const Eva::EmVector side = Cross(direction, down);
    const Eva::EmVector up = Cross(direction, side);
    const Eva::EmVector newPosition = Add(Add(position, Mul(x, side)), Mul(y, up));
    const Eva::EmVector newInterest = Add(Add(interest, Mul(x, side)), Mul(y, up));
    SetPoint(&position, newPosition);
    SetPoint(&interest, newInterest);
    camera->SetPosition(position);
    camera->SetInterest(interest);
}

// The extra views on top of that of the cameras.
void CameraSystem::AddViews(float dt) {
    if ((m_flagsa8 & FLAG_FOLLOW_CENTER) && m_centerac.Update(dt)) {
        const float rate = m_centerac.GetRate();
        Eva::EmVector center;
        CameraMobView* mob = View(m_subject90);
        if (mob && mob->m_body4d8) {
            CameraMobBody* body = mob->m_body4d8;
            Eva::EmVector bone;
            body->GetBonePosition(&bone, 4);
            const float height = body->GetHeight();
            center = reinterpret_cast<Mob*>(mob)->GetPos();
            const float top = height * 1.2f + center.y;
            float y = bone.y;
            if (y <= top) y = top;
            center.w = 1.0f;
            const CameraSkillData* data = GetSkillCamera(999, g_141568308->GetTable());
            center.y = y + data->m_near004.kinds2c[MobGetViewKind(m_subject90)].height08;
        }
        const Eva::EmVector interest = Lerp(m_camera00->GetInterest(), center, 1.0f - rate);
        m_camera00->SetInterest(interest);
        m_current10->vf24()->SetInterest(interest);
    }
    if ((m_flagsa8 & FLAG_LEAVE_DEFAULT) && m_leaveb8.Update(dt)) {
        if (GetIndex(m_current10) != INDEX_DEFAULT) {
            CameraBase* normal = m_cameras30[INDEX_DEFAULT];
            if (normal) {
                float rate = m_leaveb8.GetRate();
                normal->vf02(dt, 0, nullptr);
                Eva::EmVector position = m_current10->vf24()->GetPosition();
                Eva::EmVector interest = m_current10->vf24()->GetInterest();
                rate = 1.0f - rate;
                rate = rate * rate * rate;
                position = Lerp(position, normal->vf24()->GetPosition(), rate);
                interest = Lerp(interest, normal->vf24()->GetInterest(), rate);
                m_camera00->SetPosition(position);
                m_camera00->SetInterest(interest);
                m_current10->vf24()->SetPosition(position);
                m_current10->vf24()->SetInterest(interest);
            }
        } else {
            RemoveFlags(FLAG_LEAVE_DEFAULT);
        }
    }
    if ((m_flagsa8 & FLAG_LEAVE_INTEREST) && m_leaveInterestc4.Update(dt)) {
        if (GetIndex(m_current10) != INDEX_DEFAULT) {
            const float rate = m_leaveInterestc4.GetRate();
            const Eva::EmVector goal = m_cameras30[INDEX_DEFAULT]->vf24()->GetInterest();
            const Eva::EmVector interest = Lerp(m_camera00->GetInterest(), goal, 1.0f - rate);
            m_camera00->SetInterest(interest);
            m_current10->vf24()->SetInterest(interest);
        } else {
            RemoveFlags(FLAG_LEAVE_INTEREST);
        }
    }
    if (m_flagsa8 & FLAG_VIEW_OFFSET) MoveCamera(m_camera00, m_viewOffsetXa0, m_viewOffsetYa4);
}
}}}
