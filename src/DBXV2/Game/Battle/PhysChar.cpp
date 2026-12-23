#include "Game/Battle/PhysChar.h"

#include <math.h>

#include "Game/Battle/Mob.h"
#include "Game/Battle/PhysCharHavok.h"
#include "Game/Common/FrameTiming.h"
#include "XG/HavokCommand.h"
#include "XG/MapHelper.h"

namespace XG {

void sub_140c9e0c0(MapPhysicsWorld* physics, MapBodyId body, float value, int arg4);  // acts at once
void sub_140c9ec20(MapPhysicsWorld* physics, MapBodyId body);

namespace Game {
namespace Battle {

struct PhysObject {
    static void* operator new(size_t size) { return AllocPhysics(static_cast<int>(size)); }
    static void operator delete(void*, size_t) {}
};

struct PhysCharContactEvent {
    unsigned char m_unknown00[8];
    MapBodyId m_bodies08[2];
    unsigned char m_unknown10;
    unsigned char m_kind11;  // 0: they touch, 1: no longer
};

struct PhysStateGround : PhysObject {
    PhysStateGround();                 // 0x140ca57f0
    void sub_140ca5c00(float value);
    void sub_140ca5c20(float value);
    void sub_140ca5c40(float value);
    void sub_140ca5c60(bool value);
    void sub_140ca5ca0(bool value);

    unsigned char m_unknown00[0x20];
};
struct PhysStateAir : PhysObject {
    PhysStateAir();                    // 0x140ca5cb0

    unsigned char m_unknown00[0x20];
};
struct PhysStateManager : PhysObject {
    PhysStateManager();                             // 0x140ca4fe0
    void sub_140ca50a0(void* state, int id);        // 0x140ca50a0 adds a state

    unsigned char m_unknown00[0x68];
};

struct PhysCharInput {
    void* m_unk00;
    unsigned char m_unk08;
    MapVector4 m_up;           // +0x10
    MapVector4 m_forward;      // +0x20
    unsigned char m_unk30;
    PhysCharGround m_ground;   // +0x40
    Eva::EmVector m_step;      // +0x70
    MapVector4 m_position;     // +0x80
    Eva::EmVector m_velocity;  // +0x90
    MapVector4 m_gravity;      // +0xa0
    MapVector4 m_unkb0[1];     // GUESS: an array
};
struct PhysCharOutput {
    MapVector4 m_velocity00[2];
};
struct PhysCharContext : PhysObject {
    PhysCharContext(void* states, int state);                          // 0x140ca5390
    void sub_140ca54f0(const PhysCharInput& input, PhysCharOutput& output);  // 0x140ca54f0
    void sub_140ca5710(int value);                                     // 0x140ca5710
    void sub_140ca5730(float value1, float value2, float value3);      // 0x140ca5730

    unsigned char m_unknown00[0x60];
};

struct PhysBaseObject {
    virtual ~PhysBaseObject();  // 0x140ab7dd0
};
struct PhysReferencedObject : PhysBaseObject {
    virtual ~PhysReferencedObject() {}
};

// What the proxy is made from.
struct PhysCharProxyInfo : PhysReferencedObject {
    PhysCharProxyInfo();  // 0x140ca2d00

    unsigned char m_unknown08[0x10];
    void* m_filter18;
    MapPhysicsWorld* m_world20;
    unsigned char m_unknown28[0x08];
    MapVector4 m_position30;
    MapVector4 m_unknown40;
    float m_unk50;
    float m_unk54;
    float m_unk58;
    float m_unk5c;
    unsigned char m_unknown60[4];
    unsigned char m_unk64;
    unsigned char m_unknown65[0xb];
    MapVector4 m_up70;
    float m_maxSlope80;
    unsigned char m_unknown84[4];
    float m_unk88;
    float m_unk8c;
    float m_unk90;
    float m_unk94;
    unsigned char m_unknown98[8];
};
static_assert(sizeof(PhysCharProxyInfo) == 0xa0, "PhysCharProxyInfo size");

struct PhysCharProxy : PhysObject {
    PhysCharProxy(const PhysCharProxyInfo& info);  // 0x140ca2da0
    virtual ~PhysCharProxy();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void CheckSupport(const Eva::EmVector& step, PhysCharGround& ground);  // slot 4
    void sub_140ca4790(const MapVector4& position);  // 0x140ca4790 acts at once

    unsigned char m_unknown08[0x8];
    MapBodyId m_body10;          // +0x10
    unsigned char m_unknown14[0xc];
    MapPhysicsWorld* m_world20;  // +0x20
    unsigned char m_unknown28[0x18];
    float m_maxSlope40;          // +0x40, a cosine
    unsigned char m_unknown44[0x4c];
};
static_assert(sizeof(PhysCharProxy) == 0x90, "allocation size");

struct PhysRayBody {
    void Reset() {
        m_body00 = 0xffffff;
        m_unk04 = 0xffff;
        m_unk08 = 0xffffffff;
        m_surface0c = 0;
        m_unk18 = nullptr;
        m_unk10 = -1;
    }

    unsigned int m_body00;
    unsigned short m_unk04;
    unsigned int m_unk08;
    int m_surface0c;
    int m_unk10;
    void* m_unk18;
};
struct PhysRayHit {
    PhysRayHit() : m_unk68(nullptr) { Reset(); }
    void Reset() {
        m_pos00.v = _mm_setzero_ps();
        m_normal10.v = _mm_setzero_ps();
        m_fraction20 = 3.40282e+38f;
        m_bodies28[0].Reset();
        m_bodies28[1].Reset();
    }

    Eva::EmVector m_pos00;
    Eva::EmVector m_normal10;
    float m_fraction20;
    PhysRayBody m_bodies28[2];  // the ray's own and the one that was hit
    void* m_unk68;
};

struct PhysMaterials {
    __int64 sub_14030a180(const PhysRayHit* hit);  // what the ground is made of
};
struct PhysMotion {
    unsigned char m_unknown00[0x3a];
    unsigned short m_unk3a;
    unsigned char m_unknown3c[0x44];
};
struct PhysMotionProperties {
    unsigned char m_unknown00[0x10];
    float m_maxSpeed10;
};

int sub_1401441a0(const Eva::EmVector* from, Eva::EmVector* to, int layers);
int sub_1401441f0(const Eva::EmVector* from, const Eva::EmVector* to, int layers, Eva::EmVector* pos,
                  Eva::EmVector* normal, PhysRayHit* hit);
int sub_140143d10(void* shape, const Eva::EmVector* from, const Eva::EmVector* to, int layers, Eva::EmVector* pos,
                  Eva::EmVector* normal, float* fraction);
int sub_140143eb0(void* shape, const Eva::EmVector* from, const Eva::EmVector* to, int layers, Eva::EmVector* pos,
                  Eva::EmVector* normal, float* fraction, PhysRayHit* hit, int* kind, void* arg10);
int sub_1402793e0(Mob* mob);
int IsTargetMobAlive(Mob* mob);           // 0x1402798f0
int sub_140092950(const void* session);
extern unsigned char* g_1415681c0;        // the battle

extern float dat_141488824;       // 0.09, a long move, squared
extern float dat_141488828;       // 0.01, a short one
extern float dat_141580ab4;       // cosines of the steepest slope
extern float dat_141580ab8;
extern MapVector4 dat_141580ac0;  // up
extern MapVector4 dat_141580ad0;  // gravity
extern MapVector4 dat_141580ae0;

namespace {

inline __m128 ToPoint(const Eva::EmVector& v) { return _mm_setr_ps(v.x, v.y, v.z, 0.0f); }

}  // namespace

PhysChar::PhysChar(void* world, Mob* owner)
    : m_world08(static_cast<MapPhysicsWorld*>(world)), m_owner10(owner), m_states60(nullptr), m_filter68(nullptr),
      m_shape70(nullptr), m_proxy78(nullptr), m_context80(nullptr), m_value88(70.0f), m_groundHeightb0(0.0f),
      m_ceilingHeightb4(0.0f), m_groundFlagsb8(0), m_upc0(Eva::EmMathConst::vUp), m_standsd0(1), m_hasFloord4(0),
      m_floorHeightd8(0.0f), m_onGrounddc(0), m_unke0(0), m_stepe4(0.0f), m_slidinge8(0), m_wallec(0), m_valueF0(0),
      m_stoppedf4(0) {}

PhysChar::~PhysChar() { PhysChar::vf03(); }

void PhysChar::Deactivate() {
    if (m_onGrounddc == 0) {
        m_onGrounddc = 1;
        if (m_world08 != nullptr && m_proxy78 != nullptr) {
            MapBodyId body = m_proxy78->m_body10;
            if (body.IsValid()) {
                GetHavok(m_world08)->QueueRemoveBody(body);
            }
        }
    }
}

void PhysChar::vf03() {
    m_world08->m_monitor.Lock();
    Release(m_states60);
    if (m_proxy78 != nullptr) {
        vf09();
        Release(m_proxy78);
    }
    Release(m_context80);
    Release(m_shape70);
    Release(m_filter68);
    m_world08->m_monitor.Unlock();
}

Eva::EmVector PhysChar::GetPos() { return m_pos90; }

void* PhysChar::GetBody() { return m_shape70; }

void PhysChar::Activate() {
    vf03();
    PhysStateManager* states = new PhysStateManager;
    m_states60 = states;
    PhysStateGround* ground = new PhysStateGround;
    ground->sub_140ca5c00(0.0f);
    ground->sub_140ca5c20(0.0f);
    ground->sub_140ca5c40(1000.0f);
    ground->sub_140ca5c60(true);
    ground->sub_140ca5ca0(true);
    static_cast<PhysStateManager*>(m_states60)->sub_140ca50a0(ground, 0);
    sub_140ab7e60(ground);
    PhysStateAir* air = new PhysStateAir;
    static_cast<PhysStateManager*>(m_states60)->sub_140ca50a0(air, 2);
    sub_140ab7e60(air);
    m_pos90 = m_owner10->m_pos1a70;
    m_newPosa0 = Eva::EmMathConst::vW;

    m_world08->m_monitor.Lock();
    {
        Eva::EmVector position = m_owner10->m_pos1a70;
        position.z += static_cast<float>(static_cast<unsigned int>(m_owner10->m_index44)) * 5.0f;
        position.y += 0.5f;
        PhysCharProxyInfo info;
        info.m_world20 = m_world08;
        info.m_position30.v = ToPoint(position);
        info.m_unk50 = m_value88;
        info.m_unk54 = 0.0f;
        info.m_unk58 = 1.0f;
        info.m_unk5c = 0.01f;
        info.m_up70.v = dat_141580ac0.v;
        info.m_maxSlope80 = 1.04719758f;
        info.m_unk88 = 1000.0f;
        info.m_unk8c = 100.0f;
        info.m_unk90 = 0.2f;
        info.m_unk94 = -0.001f;
        info.m_unk64 = 0;
        m_shape70 = vf11();
        m_filter68 = static_cast<PhysCharFilter*>(vf10());
        info.m_filter18 = m_filter68;
        m_proxy78 = new PhysCharProxy(info);
        MapBodyId* body = &m_proxy78->m_body10;
        sub_14013e5f0(reinterpret_cast<char*>(m_world08) + 0x10, *body, 100, &m_owner10);
        GetWorldBody(m_world08, *body).m_user_data = body;
        MapPhysicsWorld* world = m_world08;
        PhysMotion* motion = &(*reinterpret_cast<PhysMotion**>(reinterpret_cast<char*>(world) + 0x118))
                                 [*reinterpret_cast<unsigned int*>(GetWorldBody(world, *body).m_unknown40)];
        motion->m_unk3a = 0x3e4c;
        Deactivate();
    }
    m_context80 = new PhysCharContext(m_states60, 0);
    m_context80->sub_140ca5730(1.0f, 300.0f, 1000.0f);
    m_context80->sub_140ca5710(1);
    m_world08->m_monitor.Unlock();

    m_step20.z = 1.0f / Common::GetMeasuredFrameRate();
    m_step20.w = Common::GetMeasuredFrameRate();
    m_ground30.Set(0, 2, 0.0f, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f), _mm_setzero_ps());
    m_groundHeightb0 = 0.0f;
    m_ceilingHeightb4 = 0.0f;
    m_groundFlagsb8 = 0;
    m_upc0 = Eva::EmMathConst::vUp;
    m_standsd0 = 1;
    m_hasFloord4 = 0;
    m_floorHeightd8 = 0.0f;
    m_unke0 = 0;
    m_stepe4 = 0.0f;
    m_slidinge8 = 0;
    m_wallec = 0;
    m_valueF0 = 0;
    m_stoppedf4 = 0;
}

// Takes the normal of the ground over; returns whether the body stands on it.
inline int PhysChar::UpdateStanding() {
    if (m_ground30.m_unk01 == 2) {
        m_upc0 = Eva::EmVector(m_ground30.m_normal10.x, m_ground30.m_normal10.y, m_ground30.m_normal10.z,
                               m_ground30.m_normal10.w);
        if (m_ground30.m_unk00 == 0) {
            return 1;
        }
    }
    return 0;
}

void PhysChar::vf07() {
    if (m_onGrounddc == 0) {
        return;
    }
    MapBodyId body = m_proxy78->m_body10;
    if (body.IsValid() && HasBody(m_world08, body) && IsSimulated(m_world08, body)) {
        m_proxy78->CheckSupport(m_step20, m_ground30);
        if ((m_owner10->m_flags54 & 0x30) != 0) {
            m_ground30.m_unk01 = 0;
        }
        int stands = UpdateStanding();
        m_standsd0 = stands;
        m_owner10->m_value1cec = stands;

        PhysCharInput input;
        input.m_unk00 = nullptr;
        input.m_unk08 = 0;
        input.m_up.v = dat_141580ac0.v;
        input.m_forward.v = _mm_setzero_ps();
        input.m_unk30 = 0;
        input.m_ground.m_unk00 = m_ground30.m_unk00;
        input.m_ground.m_unk01 = m_ground30.m_unk01;
        input.m_ground.m_unk04 = m_ground30.m_unk04;
        input.m_ground.m_normal10.v = m_ground30.m_normal10.v;
        input.m_ground.m_unk20.v = m_ground30.m_unk20.v;
        input.m_step.v = m_step20.v;
        input.m_position.v = _mm_setzero_ps();
        input.m_velocity.v = _mm_setzero_ps();
        input.m_gravity.v = _mm_setzero_ps();
        PhysCharOutput output;
        m_context80->sub_140ca54f0(input, output);
    }
    const float* place = m_proxy78->m_world20->m_bodies[m_proxy78->m_body10.value & 0xffffff].m_position;
    m_pos90 = Eva::EmVector(place[0], place[1], place[2], place[3]);
    m_pos90.w = 1.0f;
    if (m_valueF0 != 0) {
        m_valueF0 = 0;
    }
    if (sub_1402793e0(m_owner10) && m_pos90.y <= -1.0f) {
        m_pos90.y = -1.0f;
        const float* now = m_proxy78->m_world20->m_bodies[m_proxy78->m_body10.value & 0xffffff].m_position;
        Eva::EmVector current;
        current.v = _mm_setr_ps(now[0], now[1], now[2], now[3]);
        MapVector4 position;
        position.v = ToPoint(m_pos90);
        if (current.y != -1.0f) {
            MapBodyId id = m_proxy78->m_body10;
            if (id.IsValid()) {
                if (m_world08 != nullptr) {
                    GetHavok(m_world08)->QueueUnknown8ad0(id, position);
                } else {
                    m_proxy78->sub_140ca4790(position);
                }
            }
        }
    }

    {
        const Eva::EmVector center = m_pos90;
        Eva::EmVector from = center;
        Eva::EmVector to = center;
        from.y += GetHeight(m_owner10->m_stats0b0) * 0.5f;
        to.y -= 200.0f;
        Eva::EmVector stop;
        Eva::EmVector normal;
        PhysRayHit hit;
        if (sub_1401441f0(&from, &to, 0x1f, &stop, &normal, &hit) && m_world08 != nullptr) {
            m_groundHeightb0 = stop.y;
            m_upc0 = normal;
            m_groundFlagsb8 = reinterpret_cast<PhysMaterials*>(m_world08)->sub_14030a180(&hit);
            if (m_groundFlagsb8 == 0xffffffff) {
                m_groundFlagsb8 = 0;
            }
        } else {
            m_groundHeightb0 = to.y;
            m_groundFlagsb8 = 0;
        }
        m_hasFloord4 = 0;
        if (sub_1401441f0(&from, &to, 0x1b, &stop, nullptr, &hit) && hit.m_bodies28[1].m_surface0c == 6) {
            m_floorHeightd8 = stop.y;
            m_hasFloord4 = 1;
        }
        to.y = center.y + 200.0f;
        if (sub_1401441f0(&from, &to, 0x1f, &stop, &normal, &hit)) {
            m_ceilingHeightb4 = stop.y;
        } else {
            m_ceilingHeightb4 = to.y;
        }
        m_stepe4 = 0.0f;
        if (m_unke0 != 0) {
            from = center;
            from.y += 0.1f;
            to = center;
            to.y -= 0.25f;
            float fraction;
            if (sub_140143d10(m_shape70, &from, &to, 0x1e, nullptr, nullptr, &fraction)) {
                Eva::EmVector place = Plus(from, Times(Eva::EmVector(fraction, fraction, fraction, fraction), Minus(to, from)));
                float down = center.y - place.y;
                float above = place.y - m_groundHeightb0;
                if (!(m_groundHeightb0 > m_pos90.y)) {
                    above = above < 0.01f ? above : 0.01f;
                }
                m_stepe4 = above + down;
            }
        }
    }
}

// The acceleration for the current action. The sister class of the lobby has a function in the same place.
inline void PhysChar::GetGravity(MapVector4& gravity) {
    int state = m_owner10->m_sub11d0.m_state3f0;
    if (state == 0x34) {
        gravity.v = _mm_setzero_ps();
        return;
    }
    if (m_standsd0 == 0) {
        if ((m_owner10->m_flags78 & 0x1000) != 0) {
            gravity.v = dat_141580ae0.v;
            return;
        }
        if ((m_owner10->m_flags54 & 0x30) == 0) {
            if (state == 0x12 && m_owner10->IsAboveGround(1.1f)) {
                gravity.v = _mm_setzero_ps();
                return;
            }
            if (m_owner10->m_sub11d0.m_state3f0 != 1) {
                gravity.v = dat_141580ae0.v;
                return;
            }
        }
    }
    if (m_slidinge8 != 0) {
        gravity.v = _mm_setr_ps(0.0f, 10.0f, 0.0f, 0.0f);
        return;
    }
    if (m_standsd0 == 0 && (m_owner10->Func0C8B00() & 0x10) != 0) {
        gravity.v = _mm_setzero_ps();
        return;
    }
    if ((m_owner10->m_flags54 & 0x30) == 0) {
        gravity.v = dat_141580ad0.v;
        return;
    }
    if (m_owner10->IsLowInAir(-1.0f) &&
        (m_owner10->m_sub11d0.m_state3f0 == 1 || m_owner10->m_sub11d0.m_state3f0 == 2)) {
        gravity.v = dat_141580ad0.v;
        return;
    }
    gravity.v = _mm_setzero_ps();
}

void PhysChar::vf06(int* frames) {
    float seconds = Common::GetFrameDelta();
    if (m_world08 == nullptr || !(seconds > 0.0f)) {
        return;
    }
    int stopped = m_stoppedf4;
    m_stoppedf4 = 0;
    Eva::EmVector move = m_owner10->GetFrameMove();
    if (m_valueF0 == 0 && (!m_owner10->IsRemote() || (m_owner10->m_flags70 & 0x2000) != 0)) {
        float distance = LengthSq(move);
        Eva::EmVector from = m_pos90;
        from.y += 0.1f;
        Eva::EmVector to = Plus(from, move);
        Eva::EmVector hit = Eva::EmMathConst::vZero;
        if (distance > dat_141488824) {
            if (sub_140143d10(m_shape70, &from, &to, 0x1f, &hit, nullptr, nullptr)) {
                Eva::EmVector direction = Minus(to, from);
                Normalize(direction);
                float length = Length(Minus(hit, from));
                move = Scale(direction, length < 0.3f ? length : 0.3f);
                if (stopped == 0) {
                    SnapToGround();
                }
                m_stoppedf4 = 1;
            }
        } else if (distance > dat_141488828) {
            if (sub_140143d10(m_shape70, &from, &to, 0x1f, &hit, nullptr, nullptr)) {
                if (stopped == 0) {
                    SnapToGround();
                }
                m_stoppedf4 = 1;
            }
        }
    } else {
        move = Eva::EmMathConst::vW;
    }
    m_unke0 = 0;
    if (m_owner10->m_sub11d0.m_state3f0 != 0x34) {
        m_unke0 = (m_owner10->m_flags54 & 0x30) == 0 ? 1 : 0;
    }
    if (m_owner10->m_sub11d0.m_state3f0 == 2) {
        m_proxy78->m_maxSlope40 = dat_141580ab8;
    } else {
        m_proxy78->m_maxSlope40 = dat_141580ab4;
    }

    PhysCharInput input;
    input.m_unk00 = nullptr;
    input.m_unk08 = 0;
    input.m_up.v = dat_141580ac0.v;
    const float* forward = m_owner10->m_dir1cd0.m;
    input.m_forward.v = _mm_setr_ps(forward[0], forward[1], forward[2], 0.0f);
    input.m_unk30 = 0;
    float rate = 1.0f / seconds;
    m_step20.z = seconds;
    m_step20.w = rate;
    input.m_step.v = m_step20.v;
    Eva::EmVector velocity = Scale(move, rate);
    input.m_velocity.v = ToPoint(velocity);
    input.m_velocity.w = 1.0f;
    const Eva::EmVector place = m_owner10->m_pos1a70;
    input.m_position.v = ToPoint(place);
    input.m_ground.m_unk00 = m_ground30.m_unk00;
    input.m_ground.m_unk01 = m_ground30.m_unk01;
    input.m_ground.m_unk04 = m_ground30.m_unk04;
    input.m_ground.m_normal10.v = m_ground30.m_normal10.v;
    input.m_ground.m_unk20.v = m_ground30.m_unk20.v;
    m_slidinge8 = 0;
    m_wallec = IsBlocked(move);
    if ((m_owner10->m_flags54 & 0x30) != 0 && m_wallec != 0) {
        m_slidinge8 = 1;
        input.m_velocity.y += 3.0f;
    }

    GetGravity(input.m_gravity);

    PhysCharOutput output;
    m_context80->sub_140ca54f0(input, output);
    if (m_valueF0 != 0) {
        MapVector4 position;
        position.v = ToPoint(m_newPosa0);
        GetHavok(m_world08)->QueueProxyPosition(m_proxy78, position);
    }
    if ((m_owner10->m_flags60 & 0x4000) != 0) {
        m_owner10->m_flags60 &= ~0x4000;
        MobBodyAnim* anim = m_owner10->m_body4d8->vf104(-1);
        if (anim != nullptr && (anim->m_flags48 & 7) != 0 && m_stoppedf4 == 0) {
            HavokMotionPropertiesId id = GetHavok(m_world08)->GetMotionPropertiesId(m_proxy78->m_body10);
            const PhysMotionProperties* properties =
                static_cast<PhysMotionProperties*>(GetHavok(m_world08)->GetMotionProperties(id));
            const float* result = reinterpret_cast<const float*>(&output.m_velocity00[0]);
            Eva::EmVector speed;
            speed.v = _mm_setr_ps(result[0], result[1], result[2], result[3]);
            if (properties->m_maxSpeed10 * properties->m_maxSpeed10 < LengthSq(speed)) {
                Eva::EmVector place = Plus(m_pos90, Scale(speed, seconds));
                MapVector4 position;
                position.v = ToPoint(place);
                GetHavok(m_world08)->QueueProxyPosition(m_proxy78, position);
                m_stoppedf4 = 1;
                MapVector4 none;
                none.v = _mm_setzero_ps();
                GetHavok(m_world08)->QueueProxyMove(m_proxy78, none, seconds);
                MapVector4 zero;
                zero.v = _mm_setzero_ps();
                GetHavok(m_world08)->QueueProxyVelocity(m_proxy78, zero);
                return;
            }
        }
    }
    GetHavok(m_world08)->QueueProxyMove(m_proxy78, output.m_velocity00[0], seconds);
    MapVector4 zero;
    zero.v = _mm_setzero_ps();
    GetHavok(m_world08)->QueueProxyVelocity(m_proxy78, zero);
}

void PhysChar::SnapToGround() {
    if (m_world08 != nullptr) {
        QueueHavokCallback(m_world08, 0, this, &PhysChar::OnSnapToGround, nullptr);
    }
}

void PhysChar::vf09() {
    if (m_onGrounddc != 0) {
        m_onGrounddc = 0;
        if (m_world08 != nullptr && m_proxy78 != nullptr) {
            MapBodyId body = m_proxy78->m_body10;
            if (body.IsValid()) {
                GetHavok(m_world08)->QueueUnknown86f0(body, 1);
            }
        }
    }
}

void PhysChar::vf05() {
    m_groundHeightb0 = 0.0f;
    m_ceilingHeightb4 = 0.0f;
    m_groundFlagsb8 = 0;
    m_upc0 = Eva::EmMathConst::vUp;
    m_standsd0 = 1;
    m_unke0 = 0;
    m_stepe4 = 0.0f;
    m_slidinge8 = 0;
    m_wallec = 0;
    m_valueF0 = 0;
    m_stoppedf4 = 0;
    vf07();
}

void PhysChar::vf04() { vf05(); }

inline void PhysChar::SetPart(int index, int on) {
    if (m_filter68 == nullptr) {
        return;
    }
    PhysPartIndex part(index);
    if (part.value < m_filter68->m_count78) {
        bool enable = on != 0;
        if (static_cast<bool>((m_filter68->m_parts70[part.value].m_flags0c >> 6) & 1) != enable) {
            m_filter68->sub_140c8d3c0(part, enable);
            QueueHavokCallback(m_world08, 0, this, &PhysChar::OnSnapToGround, nullptr);
        }
    }
}

void PhysChar::SetFirstPart(int on) { SetPart(0, on); }

void PhysChar::SetSecondPart(int on) { SetPart(1, on); }

void PhysChar::SetRadius(float value) {
    if (m_value88 != value) {
        m_value88 = value;
        if (m_proxy78 != nullptr) {
            MapBodyId body = m_proxy78->m_body10;
            if (body.IsValid()) {
                if (m_world08 != nullptr) {
                    GetHavok(m_world08)->QueueUnknown8a00(body, value);
                } else {
                    sub_140c9e0c0(m_world08, body, value, 0);
                }
            }
        }
    }
}

void PhysChar::SetPos(const Eva::EmVector& pos) {
    m_newPosa0 = pos;
    m_valueF0 = 1;
}

int PhysChar::IsBlocked(const Eva::EmVector& move) {
    Mob* owner = m_owner10;
    if ((owner->m_flags54 & 0x30) != 0 && owner->m_sub11d0.m_state3f0 != 2 && owner->m_sub11d0.m_state3f0 != 8) {
        return 0;
    }
    Eva::EmVector direction = move;
    direction.y = 0.0f;
    const Eva::EmVector center = m_pos90;
    Normalize(direction);
    Eva::EmVector end = Plus(Plus(center, move), Times(Eva::EmVector(1.0f, 1.0f, 1.0f, 1.0f), direction));
    Eva::EmVector to;
    Eva::EmVector from;
    from = center;
    from.y += 0.1f;
    to = end;
    to.y += 0.1f;
    if (!sub_1401441a0(&from, &to, 0x1f)) {
        from.y += GetHeight(owner->m_stats0b0) - GetRadius(owner->m_stats0b0);
        to.y += GetHeight(owner->m_stats0b0) - GetRadius(owner->m_stats0b0);
        if (!sub_1401441a0(&from, &to, 0x1f)) {
            return 0;
        }
    }
    from = center;
    from.y += 0.1f;
    to = from;
    to = Plus(to, move);
    if (!sub_140143d10(m_shape70, &from, &to, 0x1f, nullptr, nullptr, nullptr)) {
        return 0;
    }
    from = Minus(center, Scale(direction, 0.1f));
    end = Minus(center, Scale(direction, 0.1f));
    to = end;
    to.y += 0.3f;
    if (sub_140143d10(m_shape70, &from, &to, 0x1f, nullptr, nullptr, nullptr)) {
        return 0;
    }
    from = center;
    from.y += 0.3f;
    to = from;
    to = Plus(to, move);
    float fraction;
    int kind;
    PhysRayHit hit;
    if (sub_140143eb0(m_shape70, &from, &to, 0x1f, nullptr, nullptr, &fraction, &hit, &kind, nullptr)) {
        if ((hit.m_bodies28[1].m_body00 & 0xffffff) != 0xffffff && kind == 3) {
            return 0;
        }
        if ((m_owner10->m_flags54 & 0x30) != 0 &&
            (m_owner10->m_sub11d0.m_state3f0 == 2 || m_owner10->m_sub11d0.m_state3f0 == 8)) {
            m_unke0 = 0;
        }
    }
    return 1;
}

void* PhysChar::vf11() {
    float height = GetHeight(m_owner10->m_stats0b0);
    float radius = GetRadius(m_owner10->m_stats0b0);
    PhysPoint top;
    PhysPoint bottom;
    top.v = _mm_setr_ps(0.0f, height - radius, 0.0f, 0.0f);
    bottom.v = _mm_setr_ps(0.0f, radius, 0.0f, 0.0f);
    if (top.f[1] < bottom.f[1]) {
        top.f[1] = bottom.f[1] + 0.01f;
    }
    const int size = sub_140c899e0(8, 6, 0x18, 0x80);
    void* memory = AllocPhysics(size);
    PhysCapsuleShape* shape = new (memory) PhysCapsuleShape(top, bottom, radius);
    shape->m_size08 = static_cast<unsigned short>(size);
    return shape;
}

int PhysChar::GetLayers(int layers) { return layers | 0x10880; }

int PhysChar::IsPartOn(int index) {
    if (m_filter68 != nullptr && index < m_filter68->m_count78) {
        return (m_filter68->m_parts70[static_cast<short>(index)].m_flags0c >> 6) & 1;
    }
    return 0;
}

void PhysChar::OnContact(const PhysCharInputEvent& input, const PhysCharContactEvent& event) {
    MapBodyId own = event.m_bodies08[input.m_index20];
    MapBodyId other = event.m_bodies08[1 - input.m_index20];
    switch (event.m_kind11) {
        case 0:
            StartContact(own, other);
            break;
        case 1:
            EndContact(own, other);
            break;
    }
}

inline bool TestBit(const unsigned int* words, int index) { return ((words[index >> 5] >> (index & 31)) & 1) != 0; }

// The fighter that a body belongs to.
__forceinline void GetBodyOwner(MapPhysicsWorld* world, const MapBodyId& body, Mob*& owner) {
    owner = nullptr;
    const unsigned __int64 index = body.value & 0xffffff;
    const MapPropertyTable* table = *sub_140c7d3d0(&world->GetProperties(), 100, nullptr);
    if (table != nullptr && table->m_num > static_cast<unsigned int>(index) &&
        TestBit(table->m_bits, static_cast<unsigned int>(index))) {
        void* const* value = &table->m_values[index];
        if (value != nullptr) {
            owner = static_cast<Mob*>(*value);
        }
    }
}

void PhysChar::StartContact(const MapBodyId& own, const MapBodyId& other) {
    Mob* pusher;
    GetBodyOwner(m_world08, own, pusher);
    Mob* pushed;
    GetBodyOwner(m_world08, other, pushed);
    if (pusher != nullptr && pushed != nullptr && pusher != pushed &&
        (g_1415681c0 == nullptr || !sub_140092950(g_1415681c0 + 0x7c))) {
        const Eva::EmVector offset = pushed->m_pos1a70 - pusher->m_pos1a70;
        Eva::EmVector direction;
        direction.x = offset.x;
        direction.y = 0.0f;
        direction.z = offset.z;
        direction.w = offset.w;
        Normalize(direction);
        direction.v = _mm_mul_ps(direction.v, _mm_set1_ps(0.5f));
        pushed->m_vec1b20 = direction;
        int index = pusher->m_index44;
        if (index < 8) {
            if (index < 0) {
                index = pushed->m_index44;
            }
            ++pushed->m_contacts1b30[index];
            pushed->m_value1b50 = 0x5a0000;
        }
    }
}

void PhysChar::EndContact(const MapBodyId& own, const MapBodyId& other) {
    Mob* pusher;
    GetBodyOwner(m_world08, own, pusher);
    Mob* pushed;
    GetBodyOwner(m_world08, other, pushed);
    if (pusher != nullptr && pushed != nullptr && pusher != pushed && IsTargetMobAlive(pushed) &&
        (g_1415681c0 == nullptr || !sub_140092950(g_1415681c0 + 0x7c))) {
        pushed->RemoveContact(pusher->m_index44, 1);
    }
}

void PhysChar::OnSnapToGround(MapPhysicsWorld* world, int arg, void* user) {
    if (m_world08 != nullptr && m_proxy78 != nullptr) {
        sub_140c9ec20(m_world08, m_proxy78->m_body10);
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
