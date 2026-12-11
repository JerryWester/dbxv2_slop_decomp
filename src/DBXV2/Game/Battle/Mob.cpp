#include "Game/Battle/Mob.h"
#include "Game/Common/System/RenderSettings.h"
#include <vector>

namespace XG {
namespace Game {
namespace Battle {


struct MobModeGate {
    int IsBlocked();  // sub_1400b9180
};
}  // namespace Battle
}  // namespace Game
}  // namespace XG

extern XG::Game::Battle::MobModeGate* g_mob_mode_gate;  // dat_14157f168
extern std::vector<XG::Game::Battle::PhysWorldEntry*> g_phys_worlds;  // dat_141587a58
extern int g_mob_level_thresholds[9];  // dat_14157f99c

struct MobGlobalRates {
    unsigned char m_pad00[0xac];
    float m_rateac;  // +0xac (vf28/vf29)
};
struct MobGlobalRateHolder {
    const MobGlobalRates* Get();  // sub_1402f5220 (GUESS: name)
};
extern MobGlobalRateHolder* g_mob_rate_holder;  // dat_141568320

class MobEventCast {
public:
    virtual void vf00();
#define XG_MOB_EVENT_SLOT(n) virtual void vf##n();
    XG_MOB_EVENT_SLOT(01) XG_MOB_EVENT_SLOT(02) XG_MOB_EVENT_SLOT(03) XG_MOB_EVENT_SLOT(04)
    XG_MOB_EVENT_SLOT(05) XG_MOB_EVENT_SLOT(06) XG_MOB_EVENT_SLOT(07) XG_MOB_EVENT_SLOT(08)
    XG_MOB_EVENT_SLOT(09) XG_MOB_EVENT_SLOT(10) XG_MOB_EVENT_SLOT(11) XG_MOB_EVENT_SLOT(12)
    XG_MOB_EVENT_SLOT(13) XG_MOB_EVENT_SLOT(14) XG_MOB_EVENT_SLOT(15) XG_MOB_EVENT_SLOT(16)
    XG_MOB_EVENT_SLOT(17) XG_MOB_EVENT_SLOT(18) XG_MOB_EVENT_SLOT(19) XG_MOB_EVENT_SLOT(20)
    XG_MOB_EVENT_SLOT(21) XG_MOB_EVENT_SLOT(22) XG_MOB_EVENT_SLOT(23) XG_MOB_EVENT_SLOT(24)
    XG_MOB_EVENT_SLOT(25) XG_MOB_EVENT_SLOT(26) XG_MOB_EVENT_SLOT(27) XG_MOB_EVENT_SLOT(28)
    XG_MOB_EVENT_SLOT(29) XG_MOB_EVENT_SLOT(30) XG_MOB_EVENT_SLOT(31) XG_MOB_EVENT_SLOT(32)
    XG_MOB_EVENT_SLOT(33) XG_MOB_EVENT_SLOT(34) XG_MOB_EVENT_SLOT(35) XG_MOB_EVENT_SLOT(36)
    XG_MOB_EVENT_SLOT(37) XG_MOB_EVENT_SLOT(38) XG_MOB_EVENT_SLOT(39) XG_MOB_EVENT_SLOT(40)
    XG_MOB_EVENT_SLOT(41) XG_MOB_EVENT_SLOT(42) XG_MOB_EVENT_SLOT(43) XG_MOB_EVENT_SLOT(44)
    XG_MOB_EVENT_SLOT(45) XG_MOB_EVENT_SLOT(46) XG_MOB_EVENT_SLOT(47)
#undef XG_MOB_EVENT_SLOT
    virtual void OnMobDefeated();  // slot 48 (GUESS: name)
};

int xv2p_ProtectIsGbbMode();
MobEventCast* QmlIdToEventCast(int id);

namespace XG {
namespace Game {
namespace Battle {

Mob::~Mob() {
    vf15();
}

void Mob::vf35() {
    if (m_owned4e0 != nullptr) {
        delete m_owned4e0;
        m_owned4e0 = nullptr;
    }
}

void Mob::vf45(void* arg) {
    MobBody* body = m_body4d8;
    if (body != nullptr && vf43(1)) {
        unsigned int flags = m_flags74;
        if ((flags & 0x100) == 0) {
            unsigned int mask = 0;
            if ((flags & 0x200) != 0) {
                mask |= 1;
            }
            if ((flags & 0x400) != 0) {
                mask |= 2;
            }
            if (m_sub6430.m_layer_mask != mask) {
                for (unsigned int i = 0; i < 10; ++i) {
                    body->SetLayerWeight(i, 0.0f, ~mask);
                    body->SetLayerWeight(i, 1.0f, mask);
                }
                m_sub6430.m_layer_mask = mask;
            }
        }
        body->vf09(arg);
    }
}

#define XG_MOB_FORWARD(method, target)              \
    void Mob::method(void* arg) {                   \
        MobBody* body = m_body4d8;                  \
        if (body != nullptr && vf43(1)) {           \
            body->target(arg);                      \
        }                                           \
    }

XG_MOB_FORWARD(vf47, vf13)
XG_MOB_FORWARD(vf48, vf14)
XG_MOB_FORWARD(vf49, vf15)
XG_MOB_FORWARD(vf51, vf16)
XG_MOB_FORWARD(vf52, vf17)
XG_MOB_FORWARD(vf53, vf18)

#undef XG_MOB_FORWARD

void Mob::vf46(void* arg) {
    Common::System::RenderSettingDesc desc;
    Common::System::RenderSettings::GetDesc(desc);
    if (desc.unk0c > 0) {
        MobBody* body = m_body4d8;
        if (body != nullptr && vf43(0)) {
            body->vf11(arg);
        }
    }
}

int Mob::vf54() {
    int value = m_state4e8->m_value18;
    switch (GetBattleMode()) {
    case 1:
    case 3:
        if (value == 0) {
            return 0;
        }
        break;
    }
    return g_mob_mode_gate->IsBlocked();
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG

namespace XG {
namespace Game {
namespace Battle {

int Mob::vf11(MobMessage* message) {
    if (message->m_head08->m_target02 == m_index44) {
        if (static_cast<unsigned int>(GetBattleMode()) > 1 || message->GetType() == 0x26) {
            return 0;
        }
    }
    return 1;
}

void Mob::vf25() {
    switch (GetBattleMode()) {
    case 2:
    case 3:
        m_unk2730 = 0;
        break;
    }
    m_list2840.Clear();
    m_unk2850 = nullptr;
    m_unk2858 = nullptr;
    m_unk2860 = nullptr;
}

void Mob::vf27() {
    Func121040();
    vf22();
    if (m_bad_status.m_hook1f0 != nullptr) {
        m_bad_status.m_hook1f0->vf01();
    }
    Func0D9E10();
}

// First physics world, or null when none is registered.
inline void* GetMobPhysWorld() {
    if (static_cast<int>(g_phys_worlds.size()) > 0 && g_phys_worlds[0] != nullptr) {
        return g_phys_worlds[0]->m_world70;
    }
    return nullptr;
}

void Mob::vf34() {
    vf35();
    m_owned4e0 = new (nullptr, -1, nullptr) PhysVarChar(GetMobPhysWorld(), this);
    if (m_owned4e0 != nullptr) {
        m_owned4e0->Activate();
        m_phys_value641c = m_owned4e0->m_value88;
    }
}

void Mob::vf36(float seconds) {
    unsigned int time = static_cast<unsigned int>(seconds * 3932160.0f);
    m_bad_status.AddTime(&time);
}

void Mob::vf63() {
    m_flags78 |= 0x10;
    m_state4e8->Reset(0);
    m_flags78 |= 0x300;
    if (m_owned4e0 != nullptr) {
        m_flags78 |= 1;
    }
    m_flags54 |= 0x8000000;
    m_flags78 |= 0x20000;
    m_flags74 |= 0x800;
    if (xv2p_ProtectIsGbbMode()) {
        MobEventCast* cast = QmlIdToEventCast(m_sub1fd0.m_event_id330);
        if (cast != nullptr) {
            cast->OnMobDefeated();
        }
    }
}

int Mob::vf81() {
    if (vf77(-1) == 11) {
        return 0;
    }
    if (vf62() == 0 && vf77(-1) == 12) {
        return 0;
    }
    return 1;
}

void Mob::vf83(int enable, void*, void*, void*, unsigned char* out5, short* out6, short* out7) {
    if (enable) {
        *out5 = 0;
        *out6 = 0;
        *out7 = 0x21;
    }
}

void Mob::vf84(int enable, void*, void*, void*, void*, void*, void*, int* out8, int* out9) {
    if (enable) {
        *out8 = 0;
        *out9 = 0x3a;
    }
}

// Per-level awoken-skill classes (dat_140f6c340); vf29 skips class 4.
static const int s_level_class[9] = {0, 0, 0, 0, 1, 1, 2, 4, 5};

// [28] 0x1400c7fe0
float Mob::vf28() {
    float value = static_cast<float>(m_stats0b0.m_base78);
    int state = m_sub11d0.m_state3f0;
    int awoken = 0;
    int level = -1;
    if (state == 0x12 || state == 0x33) {
        int index = -1;
        int skill_level = m_sub11d0.m_level0b8;
        if (skill_level >= g_mob_level_thresholds[0]) {
            for (int i = 0; i < 9; ++i) {
                if (skill_level < g_mob_level_thresholds[i]) {
                    break;
                }
                index = i;
            }
        }
        if (static_cast<unsigned int>(index) <= 8 && s_level_class[index] >= 0) {
            awoken = 1;
            MobAwokenSkill* skill = m_sub11d0.FindAwokenSkill();
            if (skill != nullptr) {
                level = skill->m_level36;
            }
            switch (level) {
            case 1:
            case 10:
                value = static_cast<float>(m_stats0b0.m_awoken84);
                break;
            default:
                value = static_cast<float>(m_stats0b0.m_awoken80);
                break;
            }
        }
        float rate = m_stats0b0.Func17E80(m_index44);
        if (awoken) {
            switch (level) {
            case 1:
            case 10:
                rate = m_stats0b0.Func18350(m_index44);
                break;
            default:
                rate = m_stats0b0.Func181B0(m_index44);
                break;
            }
        }
        value *= rate;
    }
    if (m_flags64 & 0x10) {
        value *= g_mob_rate_holder->Get()->m_rateac;
    }
    return value * m_sub2328.m_scale24;
}

// [29] 0x1400c8130
float Mob::vf29() {
    float value = static_cast<float>(m_stats0b0.m_base7c);
    int state = m_sub11d0.m_state3f0;
    int awoken = 0;
    int level = -1;
    if (state == 0x12 || state == 0x33) {
        int index = -1;
        int skill_level = m_sub11d0.m_level0b8;
        if (skill_level >= g_mob_level_thresholds[0]) {
            for (int i = 0; i < 9; ++i) {
                if (skill_level < g_mob_level_thresholds[i]) {
                    break;
                }
                index = i;
            }
        }
        if (static_cast<unsigned int>(index) <= 8 && s_level_class[index] >= 0 && s_level_class[index] != 4) {
            awoken = 1;
            MobAwokenSkill* skill = m_sub11d0.FindAwokenSkill();
            if (skill != nullptr) {
                level = skill->m_level36;
            }
            switch (level) {
            case 1:
            case 10:
                value = static_cast<float>(m_stats0b0.m_awoken84);
                break;
            default:
                value = static_cast<float>(m_stats0b0.m_awoken80);
                break;
            }
        }
        float rate = m_stats0b0.Func18010(m_index44);
        if (awoken) {
            switch (level) {
            case 1:
            case 10:
                rate = m_stats0b0.Func18350(m_index44);
                break;
            default:
                rate = m_stats0b0.Func181B0(m_index44);
                break;
            }
        }
        value *= rate;
    }
    if (m_flags64 & 0x10) {
        value *= g_mob_rate_holder->Get()->m_rateac;
    }
    return value * m_sub2328.m_scale24;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
