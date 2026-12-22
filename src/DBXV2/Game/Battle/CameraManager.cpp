#include "Game/Battle/CameraManager.h"
#include "Game/Battle/CameraMotion.h"
#include "Game/Common/Scene.h"
#include "XG/Heap.h"
#include <algorithm>
#include <string.h>

namespace XG { namespace Game { namespace Battle {

// The class at 0x1400accd0: the ten cameras of one screen and the change from
// one to another. It has no source yet, so this is only what is used here.
// Names of all members are GUESSES.
class CameraSystem {
public:
    CameraSystem();                                        // 0x1400accd0
    ~CameraSystem();                                       // 0x1400acde0
    void Init(const CameraManager::InitParam* param);      // 0x1400ad3e0
    void Release();                                        // 0x1400ad240
    void AddFlags(unsigned int flags, float a, float b);   // 0x1400ace20
    void UpdateScouter();                                  // 0x1400acf10
    void Calculate();                                      // 0x1400acf20
    void Play(const MobCameraItem* item, Mob* mob);        // 0x1400acf30
    void StopActions();                                    // 0x1400ad0b0
    void StopShake();                                      // 0x1400ad0f0
    void SetCamera(unsigned int index, CameraFixed blend); // 0x1400ad160
    void SetSubject(Mob* mob);                             // 0x1400ad1a0
    void RemoveFlags(unsigned int flags);                  // 0x1400ad210
    float GetTime();                                       // 0x1400ad2e0
    Eva::EmCamera* GetCamera();                            // 0x1400ad310
    void Func1400ad360();
    Mob* GetTarget();                                      // 0x1400ad370
    int GetIndex(const CameraBase* camera);                // 0x1400ad3a0, null: the current one
    int IsPlaying(int kind);                               // 0x1400ad9d0
    int IsFlag10();                                        // 0x1400ad9f0
    int IsSet(unsigned int flags);                         // 0x1400ada00
    int GetValue9c();                                      // 0x1400ada10
    void* Get08();                                         // 0x140098f00
    void Update();                                         // 0x1400ada20
    void Func1400adaa0();
    void Func1400adb50(int player);
    void Func1400adc60(int player);
    void Reset();                                          // 0x1400adcb0
    void ResetCamera();                                    // 0x1400add00
    void Func1400add10(void* arg);
    void ClearViewOffset();                                // 0x1400aded0
    void SetViewOffset(float x, float y);                  // 0x1400ae620
    void BlendTo(CameraBase* camera, CameraFixed blend);   // 0x1400adef0
    void Func1400ae500();
    void Func1400ae5d0();
    void Func1400ae5e0();
    void Func1400ae5f0();
    void Func1400ae610();
    void Func1400ae640();
    void Func1400ae720();
    void Shake(int kind, float time);                      // 0x1400ae8b0
    void StartEvent(const CameraEffectParam* param, Mob* mob, void* arg3, int arg4, void* arg5, void* arg6,
                    void* arg7, void* arg8, void* arg9);   // 0x1400ae8e0
    void EndEvent(float time);                             // 0x1400aee80

    unsigned char unk00[0x10];
    CameraBase* m_current10;
    CameraBase* m_last18;
    unsigned char unk20[0x10];
    CameraBase* m_cameras30[CameraManager::kCameraCount];
    unsigned char unk80[0x10];
    Mob* m_subject90;
    int m_value98;
    int m_value9c;
    unsigned char unka0[0x160 - 0xa0];
};
static_assert(sizeof(CameraSystem) == 0x160, "CameraSystem size");

// Partial views of other classes; names are GUESSES.
struct MobCameraItem {
    unsigned char unk00[0x4a];
    unsigned short m_flags4a;
};
// The line between the two screens, in the cockpit.
struct CameraDivideLine {
    void Hide();             // 0x1401c9110
    void Show(float angle);  // 0x1401c9150
};
struct CameraManagerBattle {
    unsigned char unk0000[0x3a58];
    Mob* m_mobs3a58[CameraManager::kMobCount];
    unsigned char unk3ac8[0x4a58 - 0x3ac8];
    unsigned char* m_cockpit4a58;

    Mob* GetMob(int index) { return (unsigned int)index < CameraManager::kMobCount ? m_mobs3a58[index] : nullptr; }
    CameraDivideLine* GetDivideLine() {
        return reinterpret_cast<CameraDivideLine*>(m_cockpit4a58 + 0x1b840);
    }
    void SetDivided(int divided);  // 0x140157f70
};
static inline CameraManagerBattle* GetBattle() { return reinterpret_cast<CameraManagerBattle*>(g_1415681c0); }

static const float kHalfPi = 1.5707964f;
static const int kCameraHitMask = 0x16;

inline CameraSystem* CameraManager::GetSystem(Mob* mob) const {
    int screen;
    if (View(mob)->m_index44 == m_versus28.m_mobs08[0]) {
        screen = 0;
    } else if (View(mob)->m_index44 == m_versus28.m_mobs08[1]) {
        screen = 1;
    } else {
        return nullptr;
    }
    return m_screens18[screen];
}
inline CameraSystem* CameraManager::GetSystem(int screen) const {
    if (m_versus28.m_active00 && m_versus28.m_divided04) return m_screens18[screen ? 1 : 0];
    return m_system08;
}

CameraManager::CameraManager() {
    m_system08 = nullptr;
    m_player10 = -1;
    for (int i = 0; i < kScreenCount; ++i) m_screens18[i] = nullptr;
    m_ignored58.clear();
}

CameraManager::~CameraManager() {
    Release();
}

void CameraManager::AddFlags(unsigned int flags, float a, float b) {
    if (m_system08) m_system08->AddFlags(flags, a, b);
}

void CameraManager::UpdateScouter() {
    if (m_system08) m_system08->UpdateScouter();
}

void CameraManager::Calculate() {
    if (m_system08) m_system08->Calculate();
    for (int i = 0; i < kScreenCount; ++i) {
        if (m_screens18[i] && m_versus28.m_active00) m_screens18[i]->Calculate();
    }
}

void CameraManager::Play(const MobCameraItem* item, Mob* mob) {
    if (!item || !m_system08) return;
    CameraSystem* system = m_system08;
    if (m_versus28.m_active00 && IsScreenMob(mob)) {
        CameraSystem* screen = GetSystem(mob);
        if (!screen) return;
        system = screen;
    }
    if (system) system->Play(item, mob);
}

void CameraManager::StopActions() {
    if (!m_system08) return;
    m_system08->StopActions();
    for (int i = 0; i < kScreenCount; ++i) {
        if (m_screens18[i]) m_screens18[i]->StopActions();
    }
}

void CameraManager::StopShake() {
    if (m_system08) m_system08->StopShake();
}

void CameraManager::SetCamera(unsigned int index, const CameraFixed& blend) {
    if (index > kCameraCount - 1) return;
    if (m_system08) m_system08->SetCamera(index, blend);
}

void CameraManager::SetSubject(Mob* mob) {
    if (m_system08) m_system08->SetSubject(mob);
}

void CameraManager::RemoveIgnored(int player) {
    for (std::list<Ignored>::iterator it = m_ignored58.begin(); it != m_ignored58.end();) {
        if (it->player00 == player) {
            it = m_ignored58.erase(it);
        } else {
            ++it;
        }
    }
}

void CameraManager::RemoveFlags(unsigned int flags) {
    if (m_system08) m_system08->RemoveFlags(flags);
}

void CameraManager::EndVersus() {
    if (!m_versus28.m_active00) return;
    if (m_screens18[0]) {
        m_screens18[0]->SetCamera(0, CameraFixed(0));
        m_screens18[0]->ClearViewOffset();
        m_screens18[0]->Reset();
    }
    if (m_screens18[1]) {
        m_screens18[1]->SetCamera(0, CameraFixed(0));
        m_screens18[1]->ClearViewOffset();
        m_screens18[1]->Reset();
    }
    m_versus28.m_mode28 = MODE_NORMAL;
    EndDivide();
    m_versus28.Clear();
}

void CameraManager::StartVersus(int index, int index2, int other) {
    if (m_versus28.m_active00) return;
    if (index < 0 || index > kMobCount - 1 || (unsigned int)index2 > kMobCount - 1 || (unsigned int)other > kMobCount - 1) return;
    CameraManagerBattle* battle = GetBattle();
    if (!battle) return;
    Mob* mob = battle->GetMob(index);
    if (!mob) return;
    Mob* mob2 = battle->GetMob(index2);
    if (!mob2) return;
    if (!battle->GetMob(other)) return;
    m_versus28.m_mobs08[0] = index;
    m_versus28.m_mobs08[1] = index2;
    m_versus28.m_active00 = 1;
    m_versus28.m_mode28 = MODE_VERSUS;
    m_versus28.m_other10 = other;
    m_screens18[0]->SetSubject(mob);
    m_screens18[0]->SetCamera(0, CameraFixed(0));
    m_screens18[0]->Reset();
    m_screens18[1]->SetSubject(mob2);
    m_screens18[1]->SetCamera(0, CameraFixed(0));
    m_screens18[1]->Reset();
}

void CameraManager::Release() {
    EndVersus();
    if (m_system08) {
        m_system08->Release();
        delete m_system08;
        m_system08 = nullptr;
        m_player10 = -1;
    }
    for (int i = 0; i < kScreenCount; ++i) {
        if (m_screens18[i]) {
            m_screens18[i]->Release();
            delete m_screens18[i];
            m_screens18[i] = nullptr;
        }
    }
    m_ignored58.clear();
}

Eva::EmCamera* CameraManager::GetCamera(int screen) const {
    CameraSystem* system = GetSystem(screen);
    return system ? system->GetCamera() : nullptr;
}

void* CameraManager::GetSystem08(int screen) const {
    CameraSystem* system = GetSystem(screen);
    return system ? system->Get08() : nullptr;
}

Mob* CameraManager::GetScreenMob(int screen) const {
    CameraSystem* system = GetSystem(screen);
    return system ? system->m_subject90 : nullptr;
}

float CameraManager::GetTime() const {
    return m_system08 ? m_system08->GetTime() : 0.0f;
}

Eva::EmCamera* CameraManager::GetCamera() const {
    return m_system08 ? m_system08->GetCamera() : nullptr;
}

int CameraManager::GetMode() const {
    return m_versus28.m_mode28;
}

Mob* CameraManager::GetVersusMob(int screen) const {
    if (screen < 0 || screen >= kScreenCount) return nullptr;
    if (!m_versus28.m_active00) return nullptr;
    return m_screens18[screen] ? m_screens18[screen]->m_subject90 : nullptr;
}

Mob* CameraManager::GetOtherMob() const {
    if (!m_versus28.m_active00) return nullptr;
    CameraManagerBattle* battle = GetBattle();
    return battle ? battle->GetMob(m_versus28.m_other10) : nullptr;
}

void CameraManager::Func1400b9200() {
    if (m_system08) m_system08->Func1400ad360();
}

Mob* CameraManager::GetSubject() const {
    return m_system08 ? m_system08->m_subject90 : nullptr;
}

int CameraManager::GetLastIndex() const {
    return m_system08 ? m_system08->GetIndex(m_system08->m_last18) : -1;
}

Mob* CameraManager::GetTarget() const {
    return m_system08 ? m_system08->GetTarget() : nullptr;
}

int CameraManager::GetIndex(const CameraBase* camera) const {
    return m_system08 ? m_system08->GetIndex(camera) : -1;
}

void CameraManager::Init(const InitParam* param) {
    Release();
    Release();
    m_system08 = XG_NEW CameraSystem();
    m_system08->Init(param);
    for (int i = 0; i < kScreenCount; ++i) {
        m_screens18[i] = XG_NEW CameraSystem();
        m_screens18[i]->Init(param);
    }
    m_player10 = param->m_mob08 ? View(param->m_mob08)->m_index44 : -1;
}

int CameraManager::GetValue98() const {
    return m_system08 ? m_system08->m_value98 : 0;
}

int CameraManager::IsPlaying(int kind) const {
    if (!m_system08) return 0;
    return m_system08->IsPlaying(kind);
}

int CameraManager::IsShown(Mob* mob) const {
    if (m_versus28.m_active00 && IsScreenMob(mob)) return 1;
    return IsSubject(mob);
}

int CameraManager::IsScreenMob(Mob* mob) const {
    if (mob && (View(mob)->m_index44 == m_versus28.m_mobs08[0] || View(mob)->m_index44 == m_versus28.m_mobs08[1])) return 1;
    return 0;
}

int CameraManager::IsDivided() const {
    return m_versus28.m_active00 && m_versus28.m_divided04;
}

int CameraManager::IsWatching(Mob* mob) const {
    return IsScreenMob(mob) && m_versus28.m_active00;
}

int CameraManager::IsVersus() const {
    return m_versus28.m_active00 != 0;
}

int CameraManager::IsFlag2() const {
    return m_system08 ? m_system08->IsSet(4) : 0;
}

int CameraManager::IsSubject(Mob* mob) const {
    if (!mob) return 0;
    Mob* subject = m_system08->m_subject90;
    if (subject && View(subject)->m_index44 == View(mob)->m_index44) return 1;
    return 0;
}

int CameraManager::IsIgnored(int player, int action) const {
    for (std::list<Ignored>::const_iterator it = m_ignored58.begin(); it != m_ignored58.end(); ++it) {
        if (it->player00 == player && it->action04 == action) return 1;
    }
    return 0;
}

int CameraManager::IsFlag10() const {
    return m_system08 ? m_system08->IsFlag10() : 0;
}

int CameraManager::IsSet(unsigned int flags) const {
    return m_system08 ? m_system08->IsSet(flags) : 0;
}

int CameraManager::GetValue9c() const {
    return m_system08 ? m_system08->GetValue9c() : 0;
}

void CameraManager::Update() {
    if (m_system08) m_system08->Update();
    for (int i = 0; i < kScreenCount; ++i) {
        if (m_screens18[i] && m_versus28.m_active00) m_screens18[i]->Update();
    }
}

void CameraManager::Func1400b9570() {
    if (m_system08) m_system08->Func1400adaa0();
}

void CameraManager::Func1400b9580(int player) {
    if (m_system08) m_system08->Func1400adb50(player);
}

void CameraManager::Func1400b9590(int player) {
    if (m_system08) m_system08->Func1400adc60(player);
}

void CameraManager::Reset() {
    if (m_system08) {
        m_system08->Reset();
        return;
    }
    for (int i = 0; i < kScreenCount; ++i) {
        if (m_screens18[i]) {
            m_screens18[i]->Reset();
            return;
        }
    }
    EndVersus();
}

void CameraManager::ResetCamera(Mob* mob) {
    CameraSystem* system = m_system08;
    if (IsWatching(mob)) {
        CameraSystem* screen = GetSystem(mob);
        if (!screen) return;
        system = screen;
    }
    if (system) system->ResetCamera();
}

void CameraManager::Func1400b9790(void* arg) {
    if (m_system08) m_system08->Func1400add10(arg);
}

void CameraManager::BlendTo(CameraBase* camera, CameraFixed blend) {
    if (m_system08) m_system08->BlendTo(camera, blend);
}

void CameraManager::Func1400b97d0() {
    if (m_system08) m_system08->Func1400ae500();
}

void CameraManager::Func1400b97e0() {
    if (m_system08) m_system08->Func1400ae5d0();
}

void CameraManager::AddIgnored(int player, int action) {
    Ignored item(player, action);
    if (std::find(m_ignored58.begin(), m_ignored58.end(), item) == m_ignored58.end()) m_ignored58.push_back(item);
}

void CameraManager::Func1400b98a0() {
    if (m_system08) m_system08->Func1400ae5e0();
}

void CameraManager::Func1400b98b0() {
    if (m_system08) m_system08->Func1400ae5f0();
}

void CameraManager::Func1400b98c0() {
    if (m_system08) m_system08->Func1400ae610();
}

void CameraManager::Func1400b98d0() {
    if (m_system08) m_system08->Func1400ae640();
}

void CameraManager::Func1400b98e0() {
    if (m_system08) m_system08->Func1400ae720();
}

void CameraManager::ShakeAll(int kind, float time) {
    if (m_system08) m_system08->Shake(kind, time);
    for (int i = 0; i < kScreenCount; ++i) {
        if (m_screens18[i]) m_screens18[i]->Shake(kind, time);
    }
}

void CameraManager::Shake(int kind, float time, Mob* mob) {
    if (m_system08 && !IsWatching(mob)) {
        m_system08->Shake(kind, time);
        return;
    }
    for (int i = 0; i < kScreenCount; ++i) {
        if (m_screens18[i] && m_versus28.m_active00) m_screens18[i]->Shake(kind, time);
    }
}

void CameraManager::StartEvent(const CameraEffectParam* param, Mob* mob, void* arg3, int arg4) {
    if (!param || !m_system08) return;
    CameraSystem* system = m_system08;
    if (IsWatching(mob)) {
        CameraSystem* screen = GetSystem(mob);
        if (!screen) return;
        system = screen;
    }
    if (system) system->StartEvent(param, mob, arg3, arg4, nullptr, nullptr, nullptr, nullptr, nullptr);
}

void CameraManager::Divide(float angle, float x, float y, float x2, float y2) {
    if (!m_versus28.m_active00 || m_versus28.m_divided04) return;
    m_versus28.m_angle14 = angle;
    m_versus28.m_offsets18[0][0] = x;
    m_versus28.m_offsets18[0][1] = y;
    m_versus28.m_offsets18[1][0] = x2;
    m_versus28.m_offsets18[1][1] = y2;
    m_versus28.m_divided04 = 1;
    CameraManagerBattle* battle = GetBattle();
    if (battle) {
        if (battle->m_cockpit4a58) battle->GetDivideLine()->Show(angle);
        battle->SetDivided(1);
    }
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    if (scene) {
        Common::ScreenDivisionParam param = {1, kHalfPi};
        scene->GetScreenDivision(param);
        param.num = 2;
        param.angle = m_versus28.m_angle14 * kDegToRad + kHalfPi;
        scene->SetScreenDivision(param);
    }
    if (m_screens18[0]) m_screens18[0]->SetViewOffset(m_versus28.m_offsets18[0][0], m_versus28.m_offsets18[0][1]);
    if (m_screens18[1]) m_screens18[1]->SetViewOffset(m_versus28.m_offsets18[1][0], m_versus28.m_offsets18[1][1]);
}

void CameraManager::EndDivide() {
    if (!m_versus28.m_divided04) return;
    if (m_screens18[0]) m_screens18[0]->ClearViewOffset();
    if (m_screens18[1]) m_screens18[1]->ClearViewOffset();
    m_versus28.m_divided04 = 0;
    CameraManagerBattle* battle = GetBattle();
    if (battle) {
        if (battle->m_cockpit4a58) battle->GetDivideLine()->Hide();
        battle->SetDivided(0);
    }
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    if (scene) {
        Common::ScreenDivisionParam param = {1, kHalfPi};
        scene->GetScreenDivision(param);
        param.num = 1;
        scene->SetScreenDivision(param);
    }
}

void CameraManager::EndEvent(float time) {
    if (m_system08) m_system08->EndEvent(time);
    for (int i = 0; i < kScreenCount; ++i) {
        if (m_screens18[i] && m_versus28.m_active00) m_screens18[i]->EndEvent(time);
    }
}

void CameraManager::PlayBoth(const MobCameraItem* item, Mob* mob) {
    CameraSystem* system = m_system08;
    if (IsWatching(mob)) {
        system = GetSystem(mob);
        if (!system) return;
        if (IsSubject(mob)) PlayOn(item, mob, m_system08);
    }
    PlayOn(item, mob, system);
}

void CameraManager::StartEventBoth(const CameraEffectParam* param, Mob* mob, void* arg3, int arg4, void* arg5, void* arg6,
                                   void* arg7, void* arg8) {
    CameraSystem* system = m_system08;
    if (IsWatching(mob)) {
        system = GetSystem(mob);
        if (!system) return;
        if (IsSubject(mob)) StartEventOn(param, mob, arg3, arg4, m_system08, arg5, arg6, arg7, arg8);
    }
    StartEventOn(param, mob, arg3, arg4, system, arg5, arg6, arg7, arg8);
}

CameraBase* CameraManager::GetSlot(int index) const {
    if (!m_system08) return nullptr;
    if (index < 0 || index >= kCameraCount) return nullptr;
    return m_system08->m_cameras30[index];
}

void CameraManager::PlayOn(const MobCameraItem* item, Mob* mob, CameraSystem* system) {
    if (!system) return;
    system->Play(item, mob);
    if (!(item->m_flags4a & 2)) return;
    if (system->GetIndex(nullptr) != 2) return;
    CameraMotion* motion = static_cast<CameraMotion*>(system->m_cameras30[2]);
    if (motion && motion->m_subject3c0 == mob) system->SetCamera(0, CameraFixed(0));
}

void CameraManager::StartEventOn(const CameraEffectParam* param, Mob* mob, void* arg3, int arg4, CameraSystem* system, void* arg5,
                                 void* arg6, void* arg7, void* arg8) {
    if (!system) return;
    if (system->GetIndex(nullptr) == 2) {
        CameraBase* motion = system->m_cameras30[2];
        if (motion && !motion->vf25()) system->EndEvent(0.0f);
    }
    system->StartEvent(param, mob, arg3, arg4, arg5, nullptr, arg6, arg7, arg8);
}

int StopAtWall(const Eva::EmVector* from, Eva::EmVector* to, Eva::EmVector* normal, float radius) {
    float rate;
    if (CastSphere(radius, from, to, kCameraHitMask, nullptr, normal, &rate)) {
        *to = Lerp(*from, *to, rate);
        return 1;
    }
    return 0;
}

int StopAtWall(const Eva::EmVector* from, Eva::EmVector* to, float radius) {
    float rate;
    if (CastSphere(radius, from, to, kCameraHitMask, nullptr, nullptr, &rate)) {
        *to = Lerp(*from, *to, rate);
        return 1;
    }
    return 0;
}

static __forceinline Eva::EmMatrix Multiply(const Eva::EmMatrix& a, const Eva::EmMatrix& b) {
    Eva::EmMatrix out = a;
    for (int i = 0; i < 4; ++i) {
        const Eva::EmVector row = out.Row(i);
        const float w = row.w, y = row.y, z = row.z, x = row.x;
        out.r[i] = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(w), b.r[3]), _mm_mul_ps(_mm_set1_ps(z), b.r[2])),
                              _mm_add_ps(_mm_mul_ps(_mm_set1_ps(y), b.r[1]), _mm_mul_ps(_mm_set1_ps(x), b.r[0])));
    }
    return out;
}
// As a point; the result keeps its w.
static __forceinline Eva::EmVector TransformToPoint(const Eva::EmVector& v, const Eva::EmMatrix& m) {
    return Eva::EmVector(v.y * m.m[1][0] + v.x * m.m[0][0] + v.z * m.m[2][0] + m.m[3][0],
                         v.y * m.m[1][1] + v.x * m.m[0][1] + v.z * m.m[2][1] + m.m[3][1],
                         v.y * m.m[1][2] + v.x * m.m[0][2] + v.z * m.m[2][2] + m.m[3][2],
                         v.y * m.m[1][3] + v.x * m.m[0][3] + v.z * m.m[2][3] + m.m[3][3]);
}

Eva::EmVector ProjectToScreen(const Eva::EmVector& position, Eva::EmCamera* camera) {
    if (!camera) return Eva::EmMathConst::vW;
    const Eva::EmVector point = position;
    const Eva::EmMatrix view = camera->GetViewMatrix();
    const Eva::EmMatrix viewProjection = Multiply(view, camera->GetProjectionMatrix());
    Eva::EmVector r = TransformToPoint(point, viewProjection);
    const float rate = 1.0f / r.w;
    r.x *= rate;
    r.y *= rate;
    r.z *= rate;

    Eva::EmGeDeviceContext* context = Eva::EmDraw::GetInstance()->GetGeDeviceContext(0u);
    Eva::EmViewportRange viewport;
    memset(&viewport, 0, sizeof(viewport));
    context->GetViewport(viewport);
    const float halfWidth = viewport.width * 0.5f;
    const float halfHeight = viewport.height * 0.5f;
    const float depth = viewport.max_z / (viewport.max_z - viewport.min_z);
    Eva::EmMatrix screen = Eva::EmMathConst::mIdentity;
    screen.m[0][0] = halfWidth;
    screen.m[1][1] = -halfHeight;
    screen.m[2][2] = depth;
    screen.m[3][0] = halfWidth;
    screen.m[3][1] = halfHeight;
    screen.m[3][2] = -(viewport.min_z * depth);
    r = TransformToPoint(r, screen);
    r.w = 1.0f;
    return r;
}

int StopAtHit(const Eva::EmVector* from, Eva::EmVector* to, Eva::EmVector* normal, float radius) {
    float rate;
    return CastSphere(radius, from, to, kCameraHitMask, to, normal, &rate) != 0;
}

int StopAtHit(const Eva::EmVector* from, Eva::EmVector* to, float radius) {
    float rate;
    Eva::EmVector normal;
    return CastSphere(radius, from, to, kCameraHitMask, to, &normal, &rate) != 0;
}

CameraFixedView::CameraFixedView()
    : m_kind00(0), m_time04(0.0f), m_position10(Eva::EmMathConst::vZero), m_interest20(Eva::EmMathConst::vZero),
      m_up30(Eva::EmMathConst::vZero), m_roll40(0.0f), m_fovY44(0.0f), m_aspect48(0.0f), m_nearClip4c(0.0f),
      m_farClip50(0.0f) {}

void CameraFixedView::Reset() {
    m_kind00 = 0;
    m_time04 = 0.0f;
    m_position10 = Eva::EmMathConst::vZero;
    m_interest20 = Eva::EmMathConst::vZero;
    m_up30 = Eva::EmMathConst::vZero;
    m_roll40 = 0.0f;
    m_fovY44 = 0.0f;
    m_aspect48 = 0.0f;
    m_nearClip4c = 0.0f;
    m_farClip50 = 0.0f;
}

int CameraFixedView::GetKind() const { return m_kind00; }

int CameraFixedView::IsRunning() const { return m_kind00 && m_time04 > 0.0f; }

void CameraFixedView::Capture(Eva::EmCamera* camera) {
    if (!camera) return;
    m_kind00 = 1;
    m_time04 = 15.0f;
    m_position10 = camera->GetPosition();
    m_interest20 = camera->GetInterest();
    m_up30 = camera->GetUpVector();
    m_roll40 = camera->GetRoll();
    m_fovY44 = camera->GetFovY();
    m_aspect48 = camera->GetAspect();
    m_nearClip4c = camera->GetNearClip();
    m_farClip50 = camera->GetFarClip();
}

void CameraFixedView::Update(float dt) {
    m_time04 -= dt * 60.0f;
    if (m_time04 < 0.0f) m_time04 = 0.0f;
}
}}}
