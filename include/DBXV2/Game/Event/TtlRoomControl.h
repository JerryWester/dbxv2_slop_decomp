#pragma once
#include "Game/Menu/RoomControl.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Event {

// TTL counterpart of Menu::RoomControl: Procedure::Single<TtlRoomControl>
// (vtable dat_141127060) with a non-polymorphic listener-list base at +0x48
// (TtlRoomControl vtable dat_141127078 is stored after it is built).

// GUESS: name. Room UI at +0x60 (ctor 0x1408de700, dtor 0x1408de770).
struct TtlRoomUI {
    TtlRoomUI();
    ~TtlRoomUI();
    unsigned char m_data[0x320];
};

// GUESS: names. Two-entry slot table at TtlRoomControl+0x478. The
// constructor EH table gives it its own cleanup state (out-of-line dtor
// 0x1408d9540); ~TtlRoomControl inlines that destructor.
struct TtlRoomSlots {
    void Reset() {
        m_ptr00 = nullptr;
        for (int i = 0; i < 2; ++i) {
            m_names[i].clear();
            m_a[i] = 0;
            m_b[i] = -1;
            m_c[i] = -1;
            m_d[i] = 0;
            m_e[i] = 0;
        }
    }

    void* m_ptr00;                 // +0x00
    std::wstring m_names[2];       // +0x08
    int m_a[2];                    // +0x48
    int m_b[2];                    // +0x50
    int m_c[2];                    // +0x58
    int m_d[2];                    // +0x60
    int m_e[2];                    // +0x68
    Menu::RoomSub577F0 m_seq70;    // +0x70
};
static_assert(sizeof(TtlRoomSlots) == 0x88, "slot table size");

class RoomOwnedObj {
public:
    virtual ~RoomOwnedObj() {}
};

// GUESS: name. Lobby voice manager singleton at dat_1415886d0 (0xb0 bytes,
// constructor sub_1403eab40); Lobby::CMain also loads it.
class TtlVoice : public RoomOwnedObj {
public:
    TtlVoice();
    void Func3EB300();  // sub_1403eb300
    void Load();        // sub_1403eb4a0

    unsigned char m_pad08[0x0c];
    int m_flag14;       // +0x14
    unsigned char m_pad18[0x98];
};
extern TtlVoice* g_1415886d0;  // dat_1415886d0

inline TtlVoice* GetTtlVoice() {
    if (g_1415886d0 == nullptr) g_1415886d0 = XG_NEW TtlVoice();
    return g_1415886d0;
}

class TtlRoomControl : public Common::Procedure::Single<TtlRoomControl>, public Menu::MenuListenerList {
public:
    TtlRoomControl();
    virtual ~TtlRoomControl();

private:
    void Finalize();  // sub_1408d9960
    // GUESS: names. Procedure state and job callbacks.
    void StateStart();                       // sub_1408dd610
    void UpdateJob(Job::HandlePrefix* job);  // sub_1408d9ff0
    void DrawJob(Job::HandlePrefix* job);    // sub_1408d9ee0

    TtlRoomUI m_room_ui;            // +0x60
    Menu::RoomSub602E0 m_sub380;    // +0x380
    void* m_ptrs398[4];             // +0x398
    Menu::RoomSub577F0 m_sub3b8;    // +0x3b8
    int m_unk3d0;                   // +0x3d0
    wchar_t m_name3d4[0x49];        // +0x3d4
    RoomOwnedObj* m_unk468;         // +0x468
    RoomOwnedObj* m_unk470;         // +0x470
    TtlRoomSlots m_slots;           // +0x478
    void* m_unk500[3];              // +0x500
    void* m_unk518;                 // +0x518
    RoomOwnedObj* m_unk520;         // +0x520
    XG::Monitor m_monitor;          // +0x528..+0x54f
    Menu::RoomStr16 m_sub550;       // +0x550..+0x56f
    int m_unk570;                   // +0x570
    void* m_unk578;                 // +0x578
    void* m_unk580;                 // +0x580
    int m_unk588;                   // +0x588
    int m_unk58c;                   // +0x58c
    int m_unk590;                   // +0x590
    int m_unk594;                   // +0x594
    RoomOwnedObj* m_unk598;         // +0x598
    unsigned __int64 m_unk5a0;      // +0x5a0
    unsigned __int64 m_unk5a8;      // +0x5a8
    int m_unk5b0;                   // +0x5b0
    int m_unk5b4;                   // +0x5b4
    RoomOwnedObj* m_unk5b8;         // +0x5b8
    int m_unk5c0;                   // +0x5c0
    int m_unk5c4;                   // +0x5c4
    void* m_unk5c8;                 // +0x5c8
    unsigned __int64 m_unk5d0;      // +0x5d0
    Job::HandlePrefix* m_jobs5d8[2];  // +0x5d8
    void* m_unk5e8;                 // +0x5e8
};

}  // namespace Event
}  // namespace Game
}  // namespace XG
