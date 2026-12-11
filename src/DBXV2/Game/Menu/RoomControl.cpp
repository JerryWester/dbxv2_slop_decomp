#include "Game/Menu/RoomControl.h"
#include "Job/Functor.h"
#include <cstring>

// The slot array uses the shared out-of-line string constructor and destructor.
namespace std {
extern template basic_string<wchar_t>::~basic_string();
}

namespace XG {
namespace Game {
namespace Menu {

template <class T>
Job::HandlePrefix* MenuListenerList::AddJob(Job::QueuePrefix* queue, T* owner,
                                            void (T::*callback)(Job::HandlePrefix*), void* arg) {
    typename Job::Functor<T>::Callback local = callback;
    Job::IFunctor* functor = XG_NEW Job::Functor<T>(owner, local);
    Job::HandlePrefix* job = queue->Submit(functor, arg);
    if (job) m_list.push_back(job);
    return job;
}

RoomControl::RoomControl() {
    m_ptrs6a8[0] = nullptr;
    m_ptrs6a8[1] = nullptr;
    m_ptrs6a8[2] = nullptr;
    m_ptrs6a8[3] = nullptr;
    m_ptrs6a8[4] = nullptr;
    m_unk6e8 = 0;
    std::memset(m_name6ec, 0, sizeof(m_name6ec));
    m_obj780 = nullptr;
    m_obj9f0 = nullptr;
    m_obj9f8 = nullptr;
    m_obj788 = nullptr;
    m_slots.Reset();
    m_unk930 = 0;
    m_unk938[0] = nullptr;
    m_unk938[1] = nullptr;
    m_unk938[2] = nullptr;
    m_unk950 = nullptr;
    m_obj958 = nullptr;
    m_unk9b8 = nullptr;
    m_unk9a8 = 0;
    m_unk9b0 = nullptr;
    m_flag9c0 = 0;
    m_unk9c4[0] = 0;
    m_unk9c4[1] = 0;
    m_unk9c4[2] = 0;
    m_obj9d0 = nullptr;
    m_unk_a10 = nullptr;
    m_unk_a28 = nullptr;
    m_unk_a30 = nullptr;
    for (int i = 0; i < 8; ++i) m_unk_a64[i] = 0;
    m_unk_a38 = -1;
    m_unk_a3c = -1;
    m_unk_a44 = 0;
    m_unk_a48 = 0;
    m_unk_a40 = -1;
    m_unk_a4c = 0;
    m_unk_a50 = 1;
    for (int i = 0; i < 4; ++i) m_unk_a54[i] = 0;

    if (g_141568310->GetSession()->GetMode() == 0x1c && g_141568310->GetSession()->TestFlag(2)) {
        SetState(&RoomControl::StateHost);
        m_unk_a18[0] = AddJob(sub_1402c8c40(g_141568168, 0x13), this, &RoomControl::UpdateJob, this);
    } else {
        if (sub_14076b3f0() && !sub_14076ac50()->vf10() && sub_14076ac50()->vf39()) {
            RoomPlayerList* players = sub_14076ac50()->vf41();
            wchar_t name[0x81];
            sub_1402aaf50(name, 0x81, players->GetPlayer(players->GetLocalIndex())->GetName(), 0);
            m_sub988 = name;
        }
        SetState(&RoomControl::StateGuest);
        if (m_obj9d0 != nullptr) {
            delete m_obj9d0;
            m_obj9d0 = nullptr;
        }
        m_unk9d8 = nullptr;
        m_unk9e0 = nullptr;
        m_unk9e8 = 1;
        m_unk9ec = 1;
        m_flag_a00 = 0;
        m_unk_a08 = nullptr;
        m_unk_a18[0] = AddJob(sub_1402c8c40(g_141568168, 0x13), this, &RoomControl::UpdateJob, this);
        m_unk_a18[1] = AddJob(sub_1402c8c40(g_141568168, 0x17), this, &RoomControl::DrawJob, this);
        RoomSaveReference save;
        g_14158d110->Func72F620();
    }
}

RoomControl::~RoomControl() {
    Clear();
    std::memset(m_unk_a18, 0, sizeof(m_unk_a18));

    if (m_flag9c0 != 0) {
        m_unk9c4[0] = 0;
        m_unk9c4[1] = 0;
        m_unk9c4[2] = 0;
        if (m_obj788 != nullptr) {
            m_obj788->Func56490(0, 0, 0);
        }
        m_flag9c0 = 0;
    }

    Finalize();

    if (m_obj958 != nullptr) {
        delete m_obj958;
        m_obj958 = nullptr;
    }

    g_room_menu_main->Func668700();

    if (m_obj9d0 != nullptr) {
        delete m_obj9d0;
        m_obj9d0 = nullptr;
    }

    m_unk9d8 = nullptr;
    m_unk9e0 = nullptr;
    m_unk9e8 = 1;
    m_unk9ec = 1;

    if (m_unk_a08 != nullptr) {
        sub_140363bf0(m_unk_a08);
        m_unk_a08 = nullptr;
    }

    if (m_flag_a00 != 0) {
        g_room_sys_81f0->Func364350(0x20);
        m_flag_a00 = 0;
    }

    if (m_obj780 != nullptr) {
        delete m_obj780;
        m_obj780 = nullptr;
    }
    if (m_obj788 != nullptr) {
        delete m_obj788;
        m_obj788 = nullptr;
    }
    if (m_obj9f0 != nullptr) {
        delete m_obj9f0;
        m_obj9f0 = nullptr;
    }
    if (m_obj9f8 != nullptr) {
        delete m_obj9f8;
        m_obj9f8 = nullptr;
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
