#include "Game/Lobby/LobbyCharaUnk618.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Lobby/CMapAdaptor.h"
#include "Game/Lobby/ILobbyChara.h"

namespace XG {
namespace Game {
namespace Lobby {

int sub_1404a53c0(int chara);  // 0x1404a53c0 a number for the kind of the character

extern const int dat_14109e918[LobbyCharaUnk618::KIND_COUNT];  // the effects of the kinds

namespace {

// GUESS: names. Values of ILobbyChara::m_state_id720.
enum { STATE_WALK = 2, STATE_RUN = 3 };

const float INTERVAL = 0.5f;  // seconds

inline Eva::EmVector Subtract(Eva::EmVector a, const Eva::EmVector& b) {
    a.v = _mm_sub_ps(a.v, b.v);
    return a;
}

}  // namespace

LobbyCharaUnk618::LobbyCharaUnk618(ILobbyChara* chara)
    : m_chara(chara), m_kind08(0), m_effect0c(-1) {
    m_wall_wait10 = 0.0f;
    m_step_wait14 = INTERVAL;
}

LobbyCharaUnk618::~LobbyCharaUnk618() {}

void LobbyCharaUnk618::sub_140499a50() {
    PlayMotion(m_effect0c, 1);
    m_effect0c = -1;
}

void LobbyCharaUnk618::sub_140499a80() {
    if (m_chara->m_unk5a8 != nullptr) {
        m_kind08 = sub_1404a53c0(m_chara->GetData()->m_id);
    }
}

// Each kind has an effect for the state in between, one for walking and one for running.
inline int LobbyCharaUnk618::GetEffect(int state) const {
    int effect = -1;
    if (m_kind08 >= 0 && m_kind08 < KIND_COUNT) {
        effect = dat_14109e918[m_kind08] + (state == STATE_RUN ? 2 : 1);
    }
    return effect;
}

inline void LobbyCharaUnk618::PlayStart(int effect) {
    if (effect >= 0) {
        MobVfxParam param;
        param.m_effectId00 = effect;
        param.m_owner08 = reinterpret_cast<Vfx::IVfxOwner*>(m_chara->m_vfxOwner5c8);
        g_mob_vfx_system->Play(&param, 0, 3, 1, -1, -1);
    }
}

void LobbyCharaUnk618::sub_140499ab0() {
    const int state = m_chara->m_state_id720;
    const int effect = GetEffect(state);
    if (m_effect0c != effect) {
        PlayStart(GetEffect(state));
        PlayMotion(m_effect0c, 1);
        m_effect0c = effect;
        PlayMotion(effect, 0);
    }
}

void LobbyCharaUnk618::sub_140499c40(float dt) {
    if (m_update18) {
        m_update18(dt);
    }
    if (m_chara->m_flags3c8 & LOBBY_CHARA_WALK_ONLY) {
        m_step_wait14 -= dt;
        if (m_step_wait14 < 0.0f) {
            if (m_chara->m_state_id720 == STATE_RUN) {
                if (m_chara->m_unk5c0 != nullptr) {
                    m_chara->m_unk5c0->sub_1404a1870(2, 8, 0);
                }
            } else if (m_chara->m_state_id720 == STATE_WALK) {
                if (m_chara->m_unk5c0 != nullptr) {
                    m_chara->m_unk5c0->sub_1404a1870(2, 9, 0);
                }
            }
            m_step_wait14 = INTERVAL;
        }
    }
}

void LobbyCharaUnk618::sub_140499cf0(float dt) {
    CMapAdaptor* map = CMapAdaptor::GetInstance();
    if ((m_chara->m_flags3c8 & 0x800) == 0) {
        return;
    }
    m_chara->m_flags3c8 &= ~0x400;
    m_wall_wait10 -= dt;
    if (m_wall_wait10 > 0.0f) {
        return;
    }
    m_wall_wait10 = INTERVAL;
    if (m_chara->m_state_id720 != STATE_RUN) {
        return;
    }
    const std::vector<Eva::EmVector>& places = m_chara->sub_140488030();
    Eva::EmVector position = m_chara->sub_140487df0();
    Eva::EmVector forward = m_chara->GetForward();
    for (auto it = places.begin(), last = places.end(); it != last; ++it) {
        Eva::EmVector offset = Subtract(*it, position);
        if (forward.x * offset.x + forward.z * offset.z >= 0.0f && it->y - position.y >= 0.0f) {
            Eva::EmVector level;
            level.x = offset.x;
            level.y = 0.0f;
            level.z = offset.z;
            level.w = offset.w;
            level.v = _mm_mul_ps(level.v, _mm_set1_ps(1.0f));
            Eva::EmVector end = *it;
            end.v = _mm_add_ps(end.v, level.v);
            Eva::EmVector normal;
            if (map->CastRay(&position, &end, 0x1d, &normal, nullptr, nullptr) != 0) {
                m_chara->m_flags3c8 |= 0x40000;
            }
        }
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
