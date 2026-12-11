#include "Game/Battle/Mob.h"
#include "Game/Common/System/RenderSettings.h"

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
