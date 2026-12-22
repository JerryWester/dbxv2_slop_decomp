#pragma once
#include "Game/Menu/Main.h"
#include "Game/Common/Procedure/Single.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"
#include <string>
#include <vector>

namespace XG {
namespace Netlite {
class RoomUserInfo;
}
namespace Game {
namespace Menu {

struct RoomUI {
    RoomUI();   // 0x1405dd750
    ~RoomUI();  // 0x1405dd7b0
    unsigned char m_data[0x380];
};

struct CRoomUI {
    CRoomUI();   // 0x1404624d0
    ~CRoomUI();  // 0x140462530
    unsigned char m_data[0x2b0];
};

// GUESS: vector-like triples. The constructor zeroes the three words.
struct RoomSub602E0 {  // dtor sub_1400602e0
    RoomSub602E0() : m_begin(nullptr), m_end(nullptr), m_cap(nullptr) {}
    ~RoomSub602E0();
    void* m_begin;
    void* m_end;
    void* m_cap;
};
struct RoomSub577F0 {  // dtor 0x1400577f0
    RoomSub577F0() noexcept : m_begin(nullptr), m_end(nullptr), m_cap(nullptr) {}
    ~RoomSub577F0();
    void* m_begin;
    void* m_end;
    void* m_cap;
};

// A second 16-bit string instantiation. Its destructor has the same code as
// the std::wstring destructor but is not folded with it. Default
// construction is inline; assignment from a buffer and length is out of line.
struct RoomStr16 {
    RoomStr16() noexcept {
        m_size = 0;
        m_cap = 7;
        m_buf[0] = 0;
    }
    ~RoomStr16();                                         // sub_1401b9fe0
    RoomStr16& Assign(const wchar_t* text, size_t count);  // sub_1401ba050
    RoomStr16& operator=(const wchar_t* text) {
        return Assign(text, std::char_traits<wchar_t>::length(text));
    }
    wchar_t m_buf[8];
    size_t m_size;
    size_t m_cap;
};

class RoomPoly {
public:
    virtual ~RoomPoly() {}
};

class RoomObj788 {
public:
    virtual ~RoomObj788() {}
    void Func56490(int a, int b, int c);  // sub_140656490
};

struct RoomMenuMain {
    void Func668700();  // sub_140668700
};
extern RoomMenuMain* g_room_menu_main;  // dat_1415681d0

struct RoomSys81F0 {
    void Func364350(int arg);  // sub_140364350
};
extern RoomSys81F0* g_room_sys_81f0;  // dat_1415681f0

void sub_140363bf0(void* p);

// GUESS: names. Six-entry slot table at RoomControl+0x790. The constructor
// EH table gives it its own cleanup state (out-of-line destructor
// 0x1405d0210); ~RoomControl inlines that destructor.
struct RoomSlots {
    void Reset() {
        m_ptr00 = nullptr;
        m_count08 = 0;
        for (int i = 0; i < 6; ++i) {
            m_names[i].clear();
            m_a[i] = 0;
            m_b[i] = -1;
            m_c[i] = 0;
            m_d[i] = 0;
            m_e[i] = 0;
        }
    }

    void* m_ptr00;          // +0x000
    int m_count08;          // +0x008
    std::wstring m_names[6];  // +0x010
    int m_a[6];             // +0x0d0
    int m_b[6];             // +0x0e8
    int m_c[6];             // +0x100
    int m_d[6];             // +0x118
    int m_e[6];             // +0x130
    RoomSub577F0 m_seq148;  // +0x148
    RoomStr16 m_str160;     // +0x160
    RoomStr16 m_str180;     // +0x180
};
static_assert(sizeof(RoomSlots) == 0x1a0, "slot table size");

// GUESS: names. Session view behind dat_141568310 (sub_140828ce0).
struct RoomSession {
    int GetMode() const;            // shared_vfunc_1402da3a0: +0x34
    int TestFlag(int flag);         // sub_140850b40
};
struct RoomSessionOwner {
    RoomSession* GetSession();      // sub_140828ce0
};
extern RoomSessionOwner* g_141568310;  // dat_141568310

// GUESS: names. Online player list returned by service slot 41.
struct RoomPlayer {
    const char* GetName();          // 0x140411670: this + 0x18
};
struct RoomPlayerList {
    unsigned int GetCount() const;  // ICF 0x140043140: +0x08
    int GetIndex48() const;         // ICF shared_vfunc_1400927D0: +0x48
    int GetLocalIndex() const;      // 0x140092950: +0x4c
    int GetIndex50() const;         // ICF shared_vfunc_1400B9190: +0x50
    RoomPlayer* GetPlayer(int index);  // sub_140771ea0
    Netlite::RoomUserInfo* GetUser(unsigned int index);  // sub_140771ce0: +0x68 array, 0x150 stride
    // GUESS: element view. Used by NetworkErrorManager::Check.
    struct LeftUser {
        int flag;           // +0x00: selects BHD_MSG_03_000 over BHD_MSG_01_000
        std::string name;   // +0x08
    };
    std::vector<LeftUser>* GetLeftUsers();  // ICF XG::MapShadow::vf11 0x140341080: +0x100
};
class RoomOnlineService {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual int vf10() = 0;  // +0x50
    virtual int vf11() = 0;  // +0x58
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void vf20() = 0;
    virtual void vf21() = 0;
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;
    virtual void vf25() = 0;
    virtual void vf26() = 0;
    virtual int vf27() = 0;  // +0xd8
    virtual void vf28() = 0;
    virtual void vf29() = 0;
    virtual void vf30() = 0;
    virtual void vf31() = 0;
    virtual void vf32() = 0;
    virtual void vf33() = 0;
    virtual void vf34() = 0;
    virtual void vf35() = 0;
    virtual void vf36() = 0;
    virtual void vf37() = 0;
    virtual void vf38() = 0;
    virtual int vf39() = 0;  // +0x138
    virtual void vf40() = 0;
    virtual RoomPlayerList* vf41() = 0;  // +0x148
    virtual void vf42() = 0;
    virtual void vf43() = 0;
    virtual void vf44() = 0;
    virtual void vf45() = 0;
    virtual void vf46() = 0;
    virtual void vf47() = 0;
    virtual void vf48() = 0;
    virtual void vf49() = 0;
    virtual void vf50() = 0;
    virtual void vf51() = 0;
    virtual void vf52() = 0;
    virtual void vf53(int value) = 0;  // +0x1a8
};
int sub_14076b3f0();
RoomOnlineService* sub_14076ac50();
int sub_1402aaf50(wchar_t* dst, int count, const char* src, int flags);

// GUESS: the same shared save-reference acquire/release pair that LobbyMenu
// and RecordEmblem wrap around save access.
void sub_1406a3b90();
void sub_1406a3f20();
struct RoomSaveReference {
    RoomSaveReference() { sub_1406a3b90(); }
    ~RoomSaveReference() { sub_1406a3f20(); }
};
struct RoomSave {
    void Func72F620();  // sub_14072f620
};
extern RoomSave* g_14158d110;  // dat_14158d110

struct RoomJobManager;
extern RoomJobManager* g_141568168;  // dat_141568168
Job::QueuePrefix* sub_1402c8c40(RoomJobManager* manager, int index);

class RoomControl : public Common::Procedure::Single<RoomControl>, public MenuListenerList {
public:
    RoomControl();
    virtual ~RoomControl();

private:
    void Finalize();  // sub_1405d07c0
    // GUESS: names. Procedure states and job callbacks.
    void StateHost();                       // sub_1405db640
    void StateGuest();                      // sub_1405d91a0
    void UpdateJob(Job::HandlePrefix* job);  // sub_1405d1ed0
    void DrawJob(Job::HandlePrefix* job);    // sub_1405d1d30

    RoomUI m_room_ui;                  // +0x060 (0x380B)
    CRoomUI m_croom_ui;                // +0x3e0 (0x2b0B)
    RoomSub602E0 m_sub690;             // +0x690
    void* m_ptrs6a8[5];                // +0x6a8
    RoomSub577F0 m_sub6d0;             // +0x6d0 (0x18B)
    int m_unk6e8;                      // +0x6e8
    wchar_t m_name6ec[0x49];           // +0x6ec
    RoomPoly* m_obj780;                // +0x780
    RoomObj788* m_obj788;              // +0x788
    RoomSlots m_slots;                 // +0x790..+0x930
    int m_unk930;                      // +0x930
    void* m_unk938[3];                 // +0x938
    void* m_unk950;                    // +0x950
    RoomPoly* m_obj958;                // +0x958
    XG::Monitor m_monitor;             // +0x960 (0x28B)
    RoomStr16 m_sub988;                // +0x988 (0x20B)
    int m_unk9a8;                      // +0x9a8
    void* m_unk9b0;                    // +0x9b0
    void* m_unk9b8;                    // +0x9b8
    int m_flag9c0;                     // +0x9c0
    int m_unk9c4[3];                   // +0x9c4..+0x9d0
    RoomPoly* m_obj9d0;                // +0x9d0
    void* m_unk9d8;                    // +0x9d8
    void* m_unk9e0;                    // +0x9e0
    int m_unk9e8;                      // +0x9e8
    int m_unk9ec;                      // +0x9ec
    RoomPoly* m_obj9f0;                // +0x9f0
    RoomPoly* m_obj9f8;                // +0x9f8
    int m_flag_a00;                    // +0xa00
    int m_pad_a04;                     // +0xa04
    void* m_unk_a08;                   // +0xa08
    void* m_unk_a10;                   // +0xa10
    Job::HandlePrefix* m_unk_a18[2];   // +0xa18..+0xa28
    void* m_unk_a28;                   // +0xa28
    void* m_unk_a30;                   // +0xa30
    int m_unk_a38;                     // +0xa38
    int m_unk_a3c;                     // +0xa3c
    int m_unk_a40;                     // +0xa40
    int m_unk_a44;                     // +0xa44
    int m_unk_a48;                     // +0xa48
    int m_unk_a4c;                     // +0xa4c
    int m_unk_a50;                     // +0xa50
    int m_unk_a54[4];                  // +0xa54
    int m_unk_a64[8];                  // +0xa64..+0xa84
    void* m_unk_a88;                   // +0xa88, unread so far; Event::Room allocates 0xa90 bytes
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
