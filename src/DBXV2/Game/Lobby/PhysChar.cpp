#include "Game/Lobby/ILobbyChara.h"

#include "Game/Common/FrameTiming.h"
#include "Game/Lobby/CharaStateShareBase.h"
#include "Game/Lobby/CharaStateUtil.h"
#include "Game/Lobby/LobbyPhysProxy.h"

namespace XG {

// Bodies that are not part of this unit; the names carry the address. Each of
// them queues a command for the next step of the Havok world.
void sub_140308770(MapPhysicsWorld* physics, Game::Lobby::LobbyPhysProxy* proxy, const MapVector4& value);
void sub_140308930(MapPhysicsWorld* physics, Game::Lobby::LobbyPhysProxy* proxy, const void* output, float seconds);
void sub_140308a00(MapPhysicsWorld* physics, MapBodyId body, float value);
void sub_140308a80(MapPhysicsWorld* physics, Game::Lobby::LobbyPhysProxy* proxy, const MapVector4& position);
void sub_140308c20(MapPhysicsWorld* physics, MapBodyId body, const MapVector4* transform);
void sub_140c9e0c0(MapPhysicsWorld* physics, MapBodyId body, float value, int arg4);  // acts at once

float sub_140acd2f0(const MapVector4& angle);  // 0x140acd2f0 the cosine

namespace Game {
namespace Lobby {

// What the state of the character is computed from.
struct LobbyPhysInput {
    void* m_unk00;
    unsigned char m_unk08;
    MapVector4 m_up;          // +0x10
    MapVector4 m_forward;     // +0x20
    unsigned char m_unk30;
    LobbyPhysGround m_ground; // +0x40
    Eva::EmVector m_step;     // +0x70
    MapVector4 m_position;    // +0x80
    Eva::EmVector m_velocity; // +0x90
    Eva::EmVector m_gravity;  // +0xa0
    Eva::EmVector m_unkb0;
};

struct LobbyPhysOutput {
    MapVector4 m_unk00[2];
};

struct LobbyPhysContext {
    void sub_140ca54f0(const LobbyPhysInput& input, LobbyPhysOutput& output);  // 0x140ca54f0
};

extern float dat_14158b884;       // the cosine of the usual slope
extern MapVector4 dat_14158b890;  // up
extern MapVector4 dat_14158b8a0;  // GUESS: gravity of one who may fall
extern MapVector4 dat_14158b8b0;  // GUESS: of one in the air, or without a push from vf06
extern MapVector4 dat_14158b8c0;  // GUESS: the same when 0x140489370 says so

template <class T>
static inline void Release(T*& object) {
    if (object != nullptr) {
        sub_140ab7e60(object);
        object = nullptr;
    }
}

PhysChar::PhysChar(void* world, ILobbyChara* chara, int arg3)
    : m_world08(static_cast<MapPhysicsWorld*>(world)), m_chara10(chara), m_unk60(nullptr), m_unk68(nullptr),
      m_unk70(nullptr), m_unk78(nullptr), m_proxy80(nullptr), m_context88(nullptr), m_unk90(100.0f), m_height(0.0f),
      m_kind(0), m_unkd0(Eva::EmMathConst::vUp), m_unke0(1), m_unkec(0), m_unkf0(0), m_unkf4(0.0f), m_unkf8(0),
      m_unkfc(0), m_unk100(Eva::EmMathConst::vZero), m_unk110(0), m_unk114(0), m_unk118(0), m_unk120(arg3) {
    PhysChar::vf02();
}

PhysChar::~PhysChar() {
    PhysChar::vf03();
}

void PhysChar::vf03() {
    if (m_world08 != nullptr) {
        m_world08->m_monitor.Lock();
        Release(m_unk60);
        Release(m_unk68);
        if (m_proxy80 != nullptr) {
            sub_1404b4960();
            if (m_proxy80 != nullptr) {
                sub_140ab7e60(m_proxy80);
                m_proxy80 = nullptr;
            }
        }
        Release(m_context88);
        Release(m_unk78);
        Release(m_unk70);
        m_world08->m_monitor.Unlock();
    }
}

// Puts the body into the world at the place of the character.
void PhysChar::sub_1404b36f0() {
    if (m_unkec == 0) {
        m_unkec = 1;
        if (m_world08 != nullptr && m_proxy80 != nullptr) {
            MapBodyId body = m_proxy80->m_body;
            if (body.IsValid()) {
                union {
                    MapVector4 v[4];
                    float m[4][4];
                } transform;
                Eva::EmVector position = m_chara10->m_position7f0;
                const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
                const Eva::EmVector rowX = reinterpret_cast<const Eva::EmVector&>(identity.m[0]);
                const Eva::EmVector rowY = reinterpret_cast<const Eva::EmVector&>(identity.m[1]);
                const Eva::EmVector rowZ = reinterpret_cast<const Eva::EmVector&>(identity.m[2]);
                transform.m[0][0] = rowX.x;
                transform.m[0][1] = rowX.y;
                transform.m[0][2] = rowX.z;
                transform.m[1][0] = rowY.x;
                transform.m[1][1] = rowY.y;
                transform.m[1][2] = rowY.z;
                transform.m[2][0] = rowZ.x;
                transform.m[2][1] = rowZ.y;
                transform.m[2][2] = rowZ.z;
                transform.v[3].v = _mm_setr_ps(position.x, position.y, position.z, 0.0f);
                sub_140308c20(m_world08, body, transform.v);
                sub_1403082a0(m_world08, body);
            }
        }
    }
}

Eva::EmVector PhysChar::sub_1404b3940() const {
    return m_position;
}

void PhysChar::vf06(int* frameTime) {
    int time = *frameTime;
    float seconds = (static_cast<float>(time >> 16) + static_cast<float>(time & 0xffff) * (1.0f / 65536.0f)) /
                    Common::GetNominalFrameRate();
    if (seconds > 0.0f) {
        const Eva::EmVector velocity = m_chara10->GetVelocity();
        float scale = 1.0f;
        if (m_chara10->m_unk39c == 0 && !m_chara10->IsRideAction() && LengthSq(velocity) > 1.5f) {
            scale = 0.025f;
        }
        m_unkf0 = 0;
        if (!m_chara10->IsAirborne()) {
            m_unkf0 = 1;
        }
        int state = m_chara10->m_state_id720;
        if (state == 3) {
            m_proxy80->SetMaxSlope(dat_14158b884);
        } else if (state == 4 || state == 8) {
            MapVector4 angle;
            angle.v = _mm_set_ss(0.785398185f);
            m_proxy80->SetMaxSlope(sub_140acd2f0(angle));
        } else {
            m_proxy80->SetMaxSlope(dat_14158b884);
        }

        LobbyPhysInput input;
        input.m_unk00 = nullptr;
        input.m_unk08 = 0;
        input.m_up.v = dat_14158b890.v;
        input.m_forward.v =
            _mm_setr_ps(m_chara10->m_forward930.x, m_chara10->m_forward930.y, m_chara10->m_forward930.z, 0.0f);
        input.m_unk30 = 0;
        float rate = 1.0f / seconds;
        m_step20.z = seconds;
        m_step20.w = rate;
        input.m_step.v = m_step20.v;
        input.m_ground.m_unk00 = m_ground30.m_unk00;
        input.m_ground.m_unk01 = m_ground30.m_unk01;
        input.m_ground.m_unk04 = m_ground30.m_unk04;
        input.m_ground.m_unk10.v = m_ground30.m_unk10.v;
        input.m_ground.m_unk20.v = m_ground30.m_unk20.v;
        input.m_position.v = _mm_setr_ps(m_position.x, m_position.y, m_position.z, 0.0f);
        Eva::EmVector move = velocity * Eva::EmVector(rate, rate, rate, rate) * Eva::EmVector(scale, scale, scale, scale);
        input.m_velocity.v = _mm_setr_ps(move.x, move.y, move.z, 0.0f);
        input.m_velocity.w = 1.0f;

        m_unkfc = sub_1404b4a90(velocity);
        m_unkf8 = 0;
        if (m_chara10->IsAirborne() && m_unkfc != 0) {
            m_unkf8 = 1;
            input.m_velocity.y += 3.0f;
        }
        sub_1404b5800(&input.m_gravity);

        LobbyPhysOutput output;
        m_context88->sub_140ca54f0(input, output);
        if (m_world08 != nullptr) {
            if (m_unk118 != 0) {
                MapVector4 position;
                position.v = _mm_setr_ps(m_positionb0.x, m_positionb0.y, m_positionb0.z, 0.0f);
                sub_140308a80(m_world08, m_proxy80, position);
            }
            sub_140308930(m_world08, m_proxy80, &output, seconds);
            MapVector4 zero;
            zero.v = _mm_setzero_ps();
            sub_140308770(m_world08, m_proxy80, zero);
        }
    }
}

void PhysChar::vf05() {
    m_height = 0.0f;
    m_kind = 0;
    m_unkd0 = Eva::EmMathConst::vUp;
    m_unke0 = 1;
    m_unkf0 = 0;
    m_unkf4 = 0.0f;
    m_unkf8 = 0;
    m_unkfc = 0;
    m_unk118 = 0;
    m_unk11c = 0;
    vf07();
}

// Takes the body out of the world.
void PhysChar::sub_1404b4960() {
    if (m_unkec != 0) {
        m_unkec = 0;
        if (m_world08 != nullptr && m_proxy80 != nullptr) {
            MapBodyId body = m_proxy80->m_body;
            if (body.IsValid()) {
                sub_1403086f0(m_world08, body, 1);
            }
        }
    }
}

void PhysChar::sub_1404b4a00(float value) {
    if (m_unk90 != value) {
        m_unk90 = value;
        if (m_proxy80 != nullptr) {
            MapBodyId body = m_proxy80->m_body;
            if (body.IsValid()) {
                if (m_world08 != nullptr) {
                    sub_140308a00(m_world08, body, value);
                } else {
                    sub_140c9e0c0(m_world08, body, value, 0);
                }
            }
        }
    }
}

void PhysChar::sub_1404b4a50(Eva::EmVector position) {
    if (m_unkec != 0) {
        m_positionb0 = position;
        m_unk118 = 1;
        m_unk114 = 0;
    } else {
        m_position = position;
        m_position.w = 1.0f;
    }
}

void PhysChar::sub_1404b5800(Eva::EmVector* gravity) {
    if (m_chara10->m_unk5a8 == nullptr) {
        *gravity = Eva::EmVector(0.0f, 0.0f, 0.0f, 0.0f);
        return;
    }
    if (m_chara10->m_follow608 == nullptr) {
        switch (m_chara10->m_unk39c) {
            case 1:
            case 3:
                *gravity = Eva::EmVector(0.0f, 0.0f, 0.0f, 0.0f);
                return;
        }
    }
    if ((m_chara10->m_flags3b4 & LOBBY_CHARA_ON_RIDE) != 0) {
        *gravity = Eva::EmVector(0.0f, 0.0f, 0.0f, 0.0f);
        return;
    }
    if ((m_chara10->m_flags3b4 & LOBBY_CHARA_SCRIPT) == 0 && (m_chara10->m_flags3c8 & LOBBY_CHARA_TELEPORT) != 0) {
        *gravity = Eva::EmVector(0.0f, 0.0f, 0.0f, 0.0f);
        return;
    }
    if (m_unke0 == 0) {
        if (!m_chara10->IsAirborne()) {
            gravity->v = dat_14158b8b0.v;
            if (m_chara10->sub_140489370()) gravity->v = dat_14158b8c0.v;
            return;
        }
        if ((m_chara10->m_flags3c8 & (LOBBY_CHARA_WALK_ONLY | LOBBY_CHARA_NO_AIR)) != 0) {
            gravity->v = dat_14158b8b0.v;
            return;
        }
    }
    if (m_unkf8 != 0) {
        *gravity = Eva::EmVector(0.0f, 10.0f, 0.0f, 0.0f);
        return;
    }
    if (m_unke0 == 0 && (m_chara10->GetGroundKind() & 0x10) != 0) {
        *gravity = Eva::EmVector(0.0f, 0.0f, 0.0f, 0.0f);
        return;
    }
    if (!m_chara10->IsAirborne()) {
        const int state = m_chara10->m_state_id720;
        if (state != LOBBY_STATE_FW &&
            (m_chara10->m_unk39c != 0 ||
             (state != LOBBY_STATE_NONE && (state != LOBBY_STATE_EMOTION || m_chara10->IsTalking())))) {
            gravity->v = dat_14158b8a0.v;
            return;
        }
    } else if (m_chara10->IsNearGround(-1.0f) &&
               (m_chara10->m_state_id720 == LOBBY_STATE_FW || m_chara10->m_state_id720 == LOBBY_STATE_RUN)) {
        gravity->v = dat_14158b8a0.v;
        return;
    }
    *gravity = Eva::EmVector(0.0f, 0.0f, 0.0f, 0.0f);
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
