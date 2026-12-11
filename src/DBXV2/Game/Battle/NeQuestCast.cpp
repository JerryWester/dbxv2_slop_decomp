#include "Game/Battle/NeQuestCast.h"

namespace XG {
namespace Game {
namespace Battle {

// dat_14157f0b0: the battle network manager.
struct NeNetwork {
    void Send(void* packet, int target, int finished_id);  // sub_1401fdee0
    unsigned char m_unknown00[0x50];
    int m_session50;
};
extern NeNetwork* g_ne_network;

}  // namespace Battle
namespace Common {
float GetFrameDelta();
}  // namespace Common
namespace Battle {

// The retail function repeats this loop once per queue (no call boundary).
#define NE_RESEND(Packet, queue)                                                         \
    for (auto it = (queue).begin(); it != (queue).end();) {                              \
        it->m_timer += delta;                                                            \
        if (it->m_timer > it->m_interval) {                                              \
            it->m_timer = 0.0f;                                                          \
            ++it->m_count;                                                               \
            int finished_id = it->m_count >= it->m_limit ? it->m_id : 0;                 \
            NePacketHead* head = &it->m_head;                                            \
            if (head != nullptr) {                                                       \
                head->m_session02 = g_ne_network->m_session50;                            \
                head->m_sequence04 = NextSequence();                                     \
            }                                                                            \
            {                                                                            \
                Packet packet(head);                                                     \
                g_ne_network->Send(&packet, it->m_target, finished_id);                  \
            }                                                                            \
            if (it->m_count >= it->m_limit) {                                            \
                it = (queue).erase(it);                                                  \
            } else {                                                                     \
                ++it;                                                                    \
            }                                                                            \
        }                                                                                \
    }

NeQuestCast::NeQuestCast() {
    vf01();
}

NeQuestCast::~NeQuestCast() {
    std::vector<NeElem88>().swap(m_vec048);
    std::vector<NeElem30>().swap(m_vec060);
    std::vector<NeElem30>().swap(m_vec078);
    std::vector<NeElem38>().swap(m_vec090);
    std::vector<NeElem38>().swap(m_vec0a8);
    std::vector<NeElem38>().swap(m_vec0c0);
    std::vector<NeElem34>().swap(m_vec0d8);
    std::vector<NeElem3C>().swap(m_vec0f0);
}

// Releases every queued packet list.
void NeQuestCast::vf01() {
    NeQuestCastBase::vf01();
    {
        std::vector<NeElem88> empty;
        m_vec048.swap(empty);
    }
    {
        std::vector<NeElem30> empty;
        m_vec060.swap(empty);
    }
    {
        std::vector<NeElem30> empty;
        m_vec078.swap(empty);
    }
    {
        std::vector<NeElem38> empty;
        m_vec090.swap(empty);
    }
    {
        std::vector<NeElem38> empty;
        m_vec0a8.swap(empty);
    }
    {
        std::vector<NeElem38> empty;
        m_vec0c0.swap(empty);
    }
    {
        std::vector<NeElem34> empty;
        m_vec0d8.swap(empty);
    }
    {
        std::vector<NeElem3C> empty;
        m_vec0f0.swap(empty);
    }
    {
        std::vector<NeElem34> empty;
        m_vec108.swap(empty);
    }
}

// Resends every queued packet whose interval elapsed this frame.
void NeQuestCast::vf04() {
    float delta = Common::GetFrameDelta();
    NE_RESEND(CPacketQuestCast, m_vec048)
    NE_RESEND(CPacketQuestCast_Dead, m_vec060)
    NE_RESEND(CPacketQuestCast_Rebirth, m_vec078)
    NE_RESEND(CPacketQuestCast_AreaChange, m_vec090)
    NE_RESEND(CPacketQuestCast_Paramater, m_vec0a8)
    NE_RESEND(CPacketQuestCast_Damage, m_vec0c0)
    NE_RESEND(CPacketQuestCast_Replace, m_vec0d8)
    NE_RESEND(CPacketQuestCast_Event, m_vec0f0)
    NE_RESEND(CPacketQuestCast_RisanParentChange, m_vec108)
}

#undef NE_RESEND

}  // namespace Battle
}  // namespace Game
}  // namespace XG
