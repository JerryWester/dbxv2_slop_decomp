#include "Game/Agent/Client/NonRealTimeObserver.h"

#include <cstddef>

// The target keeps these standard-library members as separate instantiations.
namespace std {
extern template void basic_string<char>::_Tidy_deallocate();
}
extern template std::vector<XG::Game::Agent::Client::NrtRecord84>::~vector();
extern template void std::vector<XG::Game::Agent::Client::NrtRecord84>::_Reallocate_exactly(size_t);

namespace XG {
namespace Game {
namespace Agent {
namespace Client {

static_assert(sizeof(NrtRecord84) == 0x84, "record stride");

NonRealTimeObserver::NonRealTimeObserver(void* owner, void* context)
    : m_unk3be0(nullptr),
      m_unk3be8(0),
      m_ref3c38(nullptr),
      m_ref3c60(nullptr),
      m_unk3c68(2),
      m_unk3d20(0),
      m_unk4038(0),
      m_owner40e8(owner),
      m_context40f0(context),
      m_client40f8(nullptr),
      m_seed4100(4),
      m_unk4108(0),
      m_unk410c(10),
      m_unk4150(nullptr),
      m_seed4158(0),
      m_unk4160(nullptr),
      m_unk4168(0) {
    m_records4110.reserve(0x20);
    static_assert(offsetof(NonRealTimeObserver, m_sub3768) == 0x3768, "slot tables");
    static_assert(offsetof(NonRealTimeObserver, m_box3af8) == 0x3af8, "box 3af8");
    static_assert(offsetof(NonRealTimeObserver, m_box3c80) == 0x3c80, "box 3c80");
    static_assert(offsetof(NonRealTimeObserver, m_texts40a8) == 0x40a8, "texts");
    static_assert(offsetof(NonRealTimeObserver, m_records4110) == 0x4110, "records");
    static_assert(sizeof(NonRealTimeObserver) == 0x4170, "observer size");
}

inline void NonRealTimeObserver::Finalize() {
    if (m_client40f8 != nullptr) {
        m_client40f8->Stop();
        if (m_client40f8 != nullptr) {
            delete m_client40f8;
        }
        m_client40f8 = nullptr;

        m_sub0008.Reset();
        m_sub02d8.Reset();
        m_unk4108 = 0;
        m_sub3768.Reset();

        m_slots0840.m_flag = 0;
        for (unsigned char i = 0; i < 0x14; ++i) {
            m_slots0840.m_order[i] = i;
        }
        m_slots17f8.m_flag = 0;
        for (unsigned char i = 0; i < 0x14; ++i) {
            m_slots17f8.m_order[i] = i;
        }
        m_slots27b0.m_flag = 0;
        for (unsigned char i = 0; i < 0x14; ++i) {
            m_slots27b0.m_order[i] = i;
        }

        m_sub3780.Reset();
        m_sub37a0.Clear();
        m_unk4168 = 0;
        m_list4130.Reset();
        m_unk4160 = nullptr;
        m_records4110.clear();
    }
}

NonRealTimeObserver::~NonRealTimeObserver() {
    Finalize();
}

}  // namespace Client
}  // namespace Agent
}  // namespace Game
}  // namespace XG
