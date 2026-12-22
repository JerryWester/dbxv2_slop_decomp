#include "Game/ContontoTV/Volume.h"
#include "Game/Lobby/CMap.h"
#include "Game/Common/Scene.h"
#include <float.h>
#include <math.h>
#include <algorithm>
#include <new>
#include "Eva/EmCamera.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Common/FileSystemAccess.h"
#include "XG/Heap.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace ContontoTV {

using Eva::EmVector;

// The map of the lobby. GUESS: what each of these returns.
struct MapWorld;
struct MapObjectList {
    int unknown00;
    int count;  // +0x04
};
struct MapObject {
    unsigned char unknown00[0xa0];
    Eva::EmMatrix matrix;  // +0xa0
};
struct MapManager {  // Singleton at 0x141585210
    MapManager();
    void* unknown00;
};
extern MapManager* g_141585210;

int sub_1403f76d0(Lobby::CMap* map);   // map loaded
int sub_1403f7720(Lobby::CMap* map);   // map ready
MapWorld* sub_1403f6f40(Lobby::CMap* map, int index);
void sub_1403b2b70(MapManager* self);
MapObjectList* sub_140345790(MapWorld* world, const char* name);
MapObject* sub_14033a370(MapObjectList* list, int index, MapWorld* world);

extern const char* g_141494f18;  // data/stage/LBY/LBY.ctvvmpd

// How far something is along its range, and how much is left.
struct Rate {
    Rate() : done(0.0f), left(0.0f) {}
    Rate(float done_, float left_) : done(done_), left(left_) {}
    float done;
    float left;
};

static __forceinline float Clamp(float value, float low, float high) {
    return value < low ? low : (std::min)(value, high);
}

Rate MakeRate(float value, float start, float end, int curve) {
    if (start >= end) return Rate();
    float t = (Clamp(value, start, end) - start) / (end - start);
    float u = 1.0f - t;
    float ease_in = t * t;
    float ease_out = 1.0f - u * u;
    switch (curve) {
    case 0:
        return Rate(t, u);
    case 1:
        return Rate(ease_in, 1.0f - ease_in);
    case 2:
        return Rate(ease_out, 1.0f - ease_out);
    }
    return Rate();
}

namespace {
const float kFadeTime = 1.0f;

__forceinline Volume::Gains MakeGains(float television, float music, float unknown08, float unknown0c) {
    Volume::Gains gains = {television, music, unknown08, unknown0c};
    return gains;
}

__forceinline Vector4 MakeVector(float x, float y, float z, float w) {
    Vector4 r = {x, y, z, w};
    return r;
}
// Vector4 seen as an SSE vector.
__forceinline EmVector ToVector(const Vector4& a) {
    EmVector r;
    r.v = _mm_loadu_ps(&a.x);
    return r;
}
__forceinline EmVector Divide(const EmVector& a, float b) {
    EmVector r;
    r.v = _mm_div_ps(a.v, _mm_set1_ps(b));
    return r;
}
__forceinline float GetLength(float x, float y, float z) { return sqrtf(y * y + x * x + z * z); }
template <class A, class B>
__forceinline float Dot(const A& a, const B& b) {
    return a.y * b.y + a.x * b.x + a.z * b.z;
}
template <class A>
__forceinline float LengthSquared(const A& a) { return Dot(a, a); }
template <class A>
__forceinline float Length(const A& a) { return sqrtf(LengthSquared(a)); }
template <class A, class B>
__forceinline float GetAngle(const A& a, const B& b) {
    return acosf(Dot(a, b) / (std::max)(sqrtf(LengthSquared(a) * LengthSquared(b)), FLT_EPSILON));
}

inline MapManager* GetMapManager() {
    if (!g_141585210) g_141585210 = new (nullptr, -1, nullptr) MapManager;
    return g_141585210;
}
}  // namespace

Volume::Volume()
    : m_param(), m_listener(), m_gains(MakeGains(0.0f, 1.0f, 1.0f, 1.0f)), m_world_balance(0), m_phase(kPhase_Off),
      m_time(0.0f), m_transition() {}

inline Volume::~Volume() {}

inline void Volume::SetPhase(int phase) {
    int& next_phase = m_transition.next_phase;
    switch (phase) {
    case kPhase_FadeToWorld:
    case kPhase_FadeFromScreen:
        m_transition.fade = {kFadeTime, m_gains, m_world_balance};
        next_phase = kPhase_World;
        SetState(&Volume::StateFade);
        break;
    case kPhase_FadeToOff:
        m_transition.fade = {kFadeTime, m_gains, kBalance_Off};
        next_phase = kPhase_Off;
        SetState(&Volume::StateFade);
        break;
    case kPhase_FadeToScreen:
        m_transition.fade = {kFadeTime, m_gains, kBalance_Screen};
        next_phase = kPhase_Screen;
        SetState(&Volume::StateFade);
        break;
    case kPhase_Off:
        m_transition.fade = Fade();
        m_time = 0.0f;
        m_gains = MakeGains(0.0f, 1.0f, 1.0f, 1.0f);
        next_phase = kPhase_Off;
        SetState(nullptr);
        break;
    case kPhase_World:
    case kPhase_Screen:
        SetState(&Volume::StateHold);
        break;
    default:
        return;
    }
    SetStep(0);
    m_phase = phase;
}

void Volume::LeaveScreen() {
    if (!m_transition.enabled) return;
    SetPhase(kPhase_FadeFromScreen);
}

void Volume::Stop() {
    m_transition.enabled = 0;
    SetPhase(kPhase_Off);
}

void Volume::Reset() {
    this->~Volume();
    new (this) Volume;
}

const Volume::Gains& Volume::GetCurrentGains() const { return m_gains; }

void Volume::Load() {
    Battle::CharacterFileHandle* file = Common::OpenFileImmediate(g_141494f18);
    if (!file) return;
    const Param* param = static_cast<const Param*>(file->GetData());
    if (!param) return;
    m_param = *param;
}

void Volume::Start(int screen) {
    CollectSources();
    if (!(m_listener.valid & screen)) UpdateListener();
    m_transition.enabled = 1;
    if (screen) {
        SetPhase(kPhase_FadeToScreen);
    } else {
        SetPhase(kPhase_FadeToWorld);
    }
}

void Volume::EnterScreen() {
    if (!m_transition.enabled) return;
    SetPhase(kPhase_FadeToScreen);
}

void Volume::Update(float elapsed) {
    // The full screen view keeps the listener it started with.
    int screen = m_phase == kPhase_FadeToScreen || m_phase == kPhase_FadeFromScreen || m_phase == kPhase_Screen;
    int keep = m_listener.valid & screen;
    if (!keep) m_listener.valid = 0;
    if (m_phase == kPhase_Off) return;
    m_time = m_time > 0.0f ? m_time - elapsed : 0.0f;
    if (!keep) UpdateListener();
    SingleBase::Update();
}

int Volume::CollectSources() {
    m_sources.clear();
    if (!Lobby::CMap::s_instance || !sub_1403f76d0(Lobby::CMap::s_instance)) return 0;
    if (!sub_1403f7720(Lobby::CMap::GetInstance())) return 0;
    sub_1403b2b70(GetMapManager());
    MapWorld* world = sub_1403f6f40(Lobby::CMap::GetInstance(), 0);
    if (world) {
        MapObjectList* list = sub_140345790(world, "ContontoTV");
        if (list) {
            for (int i = 0; i < list->count; ++i) {
                MapObject* object = sub_14033a370(list, i, world);
                if (!object) continue;
                const Eva::EmMatrix& m = object->matrix;
                EmVector position = m.Row(3);
                float scale_x = GetLength(m.m[0][0], m.m[0][1], m.m[0][2]);
                float scale_y = GetLength(m.m[1][0], m.m[1][1], m.m[1][2]);
                float scale_z = GetLength(m.m[2][0], m.m[2][1], m.m[2][2]);
                EmVector z = Divide(m.Row(2), scale_z);
                EmVector x = Divide(m.Row(0), scale_x);
                float yaw = atan2f((z.x - x.z) * 0.5f, (z.z + x.x) * 0.5f);
                Source source;
                source.position = MakeVector(position.x, position.y, position.z, position.w);
                source.shape = MakeVector(yaw, (scale_x + scale_y + scale_z) / 3.0f, 0.0f, 0.0f);
                m_sources.push_back(source);
            }
        }
    }
    return !m_sources.empty();
}

Volume::Gains Volume::GetGains(int balance) {
    switch (balance) {
    case kBalance_World:
    case kBalance_WorldOnly: {
        if (!m_listener.valid) return GetGains(kBalance_Off);
        // Each range is full at its start and empty at its end; the curve is applied to that.
        float distance = m_listener.distance;
        float start = m_param.start;
        float end = m_param.end;
        int curve = m_param.curve;
        Rate near_rate = MakeRate(MakeRate(distance, start, end, 0).left, 0.0f, 1.0f, curve);
        float gain = near_rate.done;
        float rest = 0.0f;
        for (int i = 0; i < 2; ++i) {
            const AngleParam& param = m_param.angles[i];
            float angle = m_listener.angles[i];
            float angle_start = param.start;
            float angle_end = param.end;
            int angle_curve = param.curve;
            Rate rate = MakeRate(MakeRate(angle, angle_start, angle_end, 0).left, 0.0f, 1.0f, angle_curve);
            gain *= rate.left * param.outer_gain + rate.done * param.inner_gain;
            rest = 1.0f - gain;
        }
        if (m_world_balance != kBalance_WorldOnly) return MakeGains(gain, rest, 1.0f, 1.0f);
        return MakeGains(gain, 0.0f, 1.0f, 1.0f);
    }
    case kBalance_Screen:
        return MakeGains(1.0f, 0.0f, 0.0f, 0.0f);
    case kBalance_Off:
        return MakeGains(0.0f, 1.0f, 1.0f, 1.0f);
    case kBalance_All:
        return MakeGains(1.0f, 1.0f, 1.0f, 1.0f);
    case kBalance_None:
        return MakeGains(0.0f, 0.0f, 0.0f, 0.0f);
    }
    return MakeGains(0.0f, 0.0f, 0.0f, 0.0f);
}

void Volume::UpdateListener() {
    m_listener.valid = 0;
    if (m_sources.empty()) return;
    const Eva::EmCamera* camera = Common::Scene::GetInstancePtr()->GetMainCamera();
    EmVector position;
    EmVector direction;
    if (camera) {
        position = camera->GetPosition();
        direction = camera->GetInterest() - camera->GetPosition();
    }
    std::vector<Source>::iterator source =
        std::min_element(m_sources.begin(), m_sources.end(), [&position](const Source& a, const Source& b) {
            return LengthSquared(ToVector(a.position) - position) < LengthSquared(ToVector(b.position) - position);
        });
    if (source == m_sources.end()) return;
    Vector4 front = MakeVector(-sinf(source->shape.x), 0.0f, -cosf(source->shape.x), 0.0f);
    m_listener.valid = 1;
    m_listener.angles[0] = GetAngle(front, position - ToVector(source->position));
    m_listener.angles[1] = GetAngle(direction, ToVector(source->position) - position);
    m_listener.distance = Length(ToVector(source->position) - position);
}

void Volume::StateFade() {
    switch (GetStep()) {
    case 0:
        m_time = m_transition.fade.duration;
        SetStep(1);
        // fall through
    case 1: {
        Gains from = m_transition.fade.from;
        Gains to = GetGains(m_transition.fade.to);
        float rate = 1.0f - m_time / m_transition.fade.duration;
        rate = rate < 0.0f ? 0.0f : (std::min)(rate, 1.0f);
        m_gains = MakeGains(from.television + (to.television - from.television) * rate,
                            from.music + (to.music - from.music) * rate,
                            from.unknown08 + (to.unknown08 - from.unknown08) * rate,
                            from.unknown0c + (to.unknown0c - from.unknown0c) * rate);
        if (rate == 1.0f) SetStep(2);
        break;
    }
    case 2:
        SetPhase(m_transition.next_phase);
        break;
    }
}

void Volume::StateHold() {
    switch (GetStep()) {
    case 0:
        SetStep(2);
        // fall through
    case 2:
        m_gains = m_phase == kPhase_World ? GetGains(m_world_balance) : GetGains(m_transition.fade.to);
        break;
    }
}

}  // namespace ContontoTV
}  // namespace Game
}  // namespace XG
