#include "Game/Battle/Core/MainSystem.h"
#include "Eva/EmMath.h"
#include "Game/Battle/Hit.h"
#include "Game/Battle/HitCheck.h"
#include "Game/Battle/Mob.h"
#include "Game/Common/FrameTiming.h"
#include <algorithm>

// Views of what the frame update reads.
struct MainSystemVfxParam {
    MainSystemVfxParam()
        : m_effectId00(0), m_owner08(nullptr), m_pos10(XG::Eva::EmMathConst::vW), m_dir20(XG::Eva::EmMathConst::vY), m_rot30(XG::Eva::EmMathConst::vW),
          m_scale40(XG::Eva::EmMathConst::vOne), m_value50(0), m_value54(0.0f), m_value58(0), m_value5c(0), m_value60(0), m_value64(-1), m_value68(0) {
        XG::Eva::EmVector zero;
        zero.x = 0.0f;
        zero.y = 0.0f;
        zero.z = 0.0f;
        zero.w = 0.0f;
        m_value70 = zero;
    }
    int m_effectId00;
    void* m_owner08;
    XG::Eva::EmVector m_pos10;
    XG::Eva::EmVector m_dir20;
    XG::Eva::EmVector m_rot30;
    XG::Eva::EmVector m_scale40;
    int m_value50;
    float m_value54;
    unsigned short m_value58;
    unsigned int m_value5c;
    unsigned int m_value60;
    int m_value64;
    int m_value68;
    XG::Eva::EmVector m_value70;
};
struct MainSystemVfx {
    void nt_effects_and_vfx_140965080(const MainSystemVfxParam* param, int arg3, int arg4, int arg5, int arg6, int arg7);
};
extern MainSystemVfx* dat_141568368;
struct MainSystemPhysics {
    void sub_14026a990(int object, const void* hit);  // something of the stage is hit
};
extern MainSystemPhysics* dat_1415827e8;
// Two functions with the same code, folded into 0x1400bc8e0: one for each of the modes 1 and 2 of a fighter.
void sub_1400bc8e0(XG::Game::Battle::Mob* mob);
void sub_1400bc8e0_mode2(XG::Game::Battle::Mob* mob);
int sub_140092950(const void* session);

namespace XG {
namespace Game {
namespace Battle {
namespace Core {

extern int g_141580ca4;
extern void sub_140154140(MainSystem* self);
extern void sub_1401646c0(MainSystem* self);

// Whether time goes on for a fighter.
__forceinline int MainSystem::IsMoving(Mob* mob) {
    return m_moving4af8 == mob || (m_moving4b00 & (1u << mob->m_index44)) != 0 || (!mob->GetFpfValue() && (m_flags24 & 0x100) == 0);
}

MainSystem::~MainSystem() {
    g_141580ca4 = 0;
    m_flags24 &= ~2u;
    sub_140154140(this);
    if (m_owned28 != nullptr) {
        delete m_owned28;
        m_owned28 = nullptr;
    }
}

// A frame of the fighters: they move, the hits are settled, then they are drawn up for the next frame.
void MainSystem::UpdateMobs() {
    if (!sub_140155dd0() && (m_flags24 & 1) != 0) {
        return;
    }
    for (int i = 0; i < 14; ++i) {
        if (m_players3a58[i] != nullptr) {
            m_players3a58[i]->Func0C1BC0();
        }
    }
    for (int i = 0; i < 14; ++i) {
        if (m_players3a58[i] != nullptr) {
            m_players3a58[i]->vf55();
        }
    }
    sub_1401646c0(this);
    for (int i = 0; i < 14; ++i) {
        if (m_players3a58[i] != nullptr && m_heldDamage4b08[i] > 0.0f) {
            m_players3a58[i]->Damage(m_heldDamage4b08[i], 0.0f, 1, 1, 0, 0);
        }
        if (m_players3a58[i] != nullptr) {
            int mode = m_players3a58[i]->m_mode40;
            if (mode == 1) {
                sub_1400bc8e0(m_players3a58[i]);
            } else if (mode == 2) {
                sub_1400bc8e0_mode2(m_players3a58[i]);
            }
        }
    }
    std::memset(m_heldDamage4b08, 0, sizeof(m_heldDamage4b08));
    for (int i = 0; i < 14; ++i) {
        if (m_players3a58[i] != nullptr && IsMoving(m_players3a58[i])) {
            m_players3a58[i]->vf36(Common::GetFrameDelta());
        }
    }
    UpdateHits();
    for (int i = 0; i < 14; ++i) {
        if (m_players3a58[i] != nullptr) {
            m_players3a58[i]->ResetSpeedScales();
        }
    }
    std::vector<int> order = GetPlayerOrder();
    for (unsigned int i = 0; i < order.size(); ++i) {
        Mob* mob = m_players3a58[order.at(i)];
        if (mob == nullptr) {
            continue;
        }
        if ((sub_140092950(GetLocalContext7C()) && mob->GetValue6560()) || IsMoving(mob)) {
            mob->vf59();
        }
    }
}

void MainSystem::UpdateHits() {
    Hit* hit = Hit::GetInstancePtr();
    HitCheck::Run();

    // The effect of two attacks that meet comes once in a few frames for each pair of fighters.
    std::map<std::pair<int, int>, unsigned int>::iterator it = m_mapd118.begin();
    std::map<std::pair<int, int>, unsigned int>::iterator end = m_mapd118.end();
    while (it != end) {
        ++it->second;
        if (it->second > 5) {
            m_mapd118.erase(it++);
        } else {
            ++it;
        }
    }
    MainSystemVfx* vfx = dat_141568368;
    int count = hit->GetResultCount(1);
    for (int i = 0; i < count; ++i) {
        const HitResultEntry* entry = &hit->GetResults(1)[i];
        if (entry->m_attackerLayer38 != HIT_LAYER_GUARD_PLAYER && entry->m_attackerLayer38 != HIT_LAYER_GUARD_ENEMY) {
            continue;
        }
        int first = entry->m_defender40->m_index44;
        int second = entry->m_attacker48->m_index44;
        if (first > second) {
            std::swap(first, second);
        }
        std::pair<int, int> key(first, second);
        std::map<std::pair<int, int>, unsigned int>::iterator met = m_mapd118.find(key);
        if (met != m_mapd118.end()) {
            continue;
        }
        m_mapd118.insert(std::make_pair(key, 0u));
        MainSystemVfxParam param;
        param.m_effectId00 = entry->m_unk8e > 900 ? 0x61 : 0x5f;  // a strong hit
        param.m_pos10 = *reinterpret_cast<const Eva::EmVector*>(entry->m_hitPos00);
        param.m_dir20 = *reinterpret_cast<const Eva::EmVector*>(entry->m_hitDir10);
        param.m_owner08 = &entry->m_attacker48->m_vfx9e0;
        vfx->nt_effects_and_vfx_140965080(&param, 0, -1, 0, -1, -1);
    }

    MainSystemPhysics* physics = dat_1415827e8;
    if (physics != nullptr) {
        int hits = hit->GetResultCount(0);
        for (int i = 0; i < hits; ++i) {
            const HitResultEntry* entry = &hit->GetResults(0)[i];
            if (entry->m_defenderLayer34 == HIT_LAYER_SHOT_ENEMY) {
                int object = static_cast<short>(entry->m_unkC2);
                if (entry->m_defender40 == nullptr && object >= 0) {
                    physics->sub_14026a990(object, entry);
                }
            }
        }
    }
    for (int i = 0; i < 14; ++i) {
        Mob* mob = GetPlayer(static_cast<unsigned int>(i));
        if (mob != nullptr) {
            mob->TryClash();
        }
    }
    for (int i = 0; i < 14; ++i) {
        Mob* mob = m_players3a58[i];
        if (mob != nullptr) {
            mob->m_clash2710 = 0;
            mob->m_clashIndex2714 = 0;
        }
    }
    hit->ClearResults();
}

}  // namespace Core
}  // namespace Battle
}  // namespace Game
}  // namespace XG
