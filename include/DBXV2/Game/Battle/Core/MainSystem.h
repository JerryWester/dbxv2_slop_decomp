#pragma once
#include <map>
#include <utility>
#include <vector>
#include "XG/Heap.h"
#include "XG/Monitor.h"
#include "XG/Singleton.h"

struct HitCheckBattleState;
struct HitCheckStage;

namespace XG {
namespace Game {
namespace Battle {
class Mob;
struct CombiAnnounceNotification;
struct CombiDisconnectSnapshot;
struct CombiCombinationBody;
struct BcmEntry;
struct MobGrabPlan;
struct MobHitEntry;
namespace Core {

struct MainSystemList08 {
    ~MainSystemList08();  // sub_140046b10 (0x10B)
    void Clear();         // sub_140153b80
    unsigned char m_data[0x10];
};

class MainSystemListenerBase {
public:
    ~MainSystemListenerBase() { m_list.Clear(); }
    MainSystemList08 m_list;  // +0x00 (MainSystem +0x08)
};

struct MainSystemOwned28 {
    ~MainSystemOwned28();  // sub_140152a00
};

struct MainSystemSub58 {
    ~MainSystemSub58();  // sub_14001f580
    int Func0431E0();  // observed caller ABI,0x1400431e0
    unsigned char m_data[0x08];
};

struct MainSystemSub37B8 {
    ~MainSystemSub37B8();  // sub_140170a10
    unsigned char m_data[0x08];
};

struct MainSystemSlot3978 {
    ~MainSystemSlot3978();  // sub_1400edaa0 (0x10B)
    unsigned __int64 m_data[2];
};

struct MainSystemSub3BD8 {
    ~MainSystemSub3BD8();  // sub_1402db6a0
    unsigned char m_data[0x08];
};

struct MainSystemHeapBuf {
    ~MainSystemHeapBuf() {
        if (m_ptr) XG::HeapFree(m_ptr);
    }
    void* m_ptr;
};

struct MainSystemSub4B40 {
    ~MainSystemSub4B40();  // sub_1400bfc10
    unsigned char m_data[0x08];
};

struct MainSystemSub4C80 {
    ~MainSystemSub4C80();  // sub_14017abf0
    unsigned char m_data[0x08];
};

struct MainSystemSub4D78 {
    ~MainSystemSub4D78();  // sub_14014fb40
    int sub_14014fb80(int player);               // waits for a grab (GUESS)
    void sub_14014fce0(const MobGrabPlan* plan);  // starts the grab
    void sub_14014ffc0(const MobGrabPlan* plan, int player);  // asks for it
    unsigned char m_data[0x08];
};

struct MainSystemSub4DC8 {
    ~MainSystemSub4DC8();  // sub_14014bb60
    void Func14C130(const CombiAnnounceNotification* data);  // observed caller ABI
    int Func14C7C0(int value, CombiDisconnectSnapshot* snapshot, int player);
    void Func14CD10(const CombiDisconnectSnapshot* snapshot, CombiCombinationBody* body);
    // Observed NeSystemCombination caller ABIs; meanings unknown.
    int Func14C9F0(CombiDisconnectSnapshot* snapshot, int player);
    void Func14CEF0(const CombiCombinationBody* body, CombiDisconnectSnapshot* snapshot);
    void Func14D480(CombiDisconnectSnapshot* snapshot);
    int sub_14014d140(Mob* mob);
    int sub_14014d1a0(Mob* mob, Mob* attacker);
    void sub_14014e840(int index, const CombiDisconnectSnapshot* snapshot, int player);
    void sub_14014e980(int index, const CombiDisconnectSnapshot* snapshot, int player);
    int sub_14014edf0(CombiDisconnectSnapshot* out, const CombiDisconnectSnapshot* running, Mob* mob, Mob* attacker, const MobHitEntry* entry);
    int sub_14014f2c0(CombiDisconnectSnapshot* out, Mob* mob, Mob* attacker, const BcmEntry* command, int slot, const MobHitEntry* entry,
                      int breaks);
    unsigned char m_data[0x08];
};

struct MainSystemSubCBA0 {
    ~MainSystemSubCBA0();  // sub_1400edbd0
    unsigned char m_data[0x08];
};

struct MainSystemSubCBD8 {
    ~MainSystemSubCBD8();  // sub_140171450
    unsigned char m_data[0x08];
};

struct MainSystemSubD5E0 {
    ~MainSystemSubD5E0();  // sub_1401a09d0
    unsigned char m_data[0x08];
};

struct MainSystemSubF3B8 {
    ~MainSystemSubF3B8();  // sub_14019e500
    unsigned char m_data[0x08];
};

class MainSystem : public MainSystemListenerBase, public XG::Singleton<MainSystem> {
public:
    virtual ~MainSystem();
    int IsGbbMode();  // caller ABI, ICF 0x140086cb0 (also StyleBattleSystem)
    int Func155E40();
    int Func156120(int value);
    int Func156360();
    int Func156210(int local, int target);
    int sub_140156480(int index, int other);  // of the same side
    int sub_140155dd0();
    std::vector<int> GetPlayerOrder();        // sub_140155060
    void UpdateMobs();                        // 0x14015db50 (GUESS: name)
    void UpdateHits();                        // 0x14015de20 (GUESS: name)
    int IsMoving(Mob* mob);
    void* GetLocalContext7C() { return reinterpret_cast<unsigned char*>(this) + 0x7c; }

    // Bounded lookup observed in network-event callers; name is descriptive.
    Mob* GetPlayer(unsigned int index) {
        return index < 14 ? m_players3a58[index] : nullptr;
    }
    Mob* GetPlayer(char index) {
        return static_cast<unsigned char>(index) < 14 ? m_players3a58[index] : nullptr;
    }
    Mob* GetPlayer(unsigned char index) {
        return index < 14 ? m_players3a58[index] : nullptr;
    }

    unsigned char m_pad18[0x0c];       // +0x18..+0x23
    unsigned int m_flags24;            // +0x24
    MainSystemOwned28* m_owned28;      // +0x28
    XG::Monitor m_monitor;             // +0x30..+0x57
    MainSystemSub58 m_sub58;           // +0x58
    unsigned char m_pad60[0x3758];     // +0x60..+0x37b7
    MainSystemSub37B8 m_sub37b8;       // +0x37b8
    unsigned char m_pad37c0[0x1b8];    // +0x37c0..+0x3977
    MainSystemSlot3978 m_slots[14];    // +0x3978..+0x3a57
    Mob* m_players3a58[14];           // +0x3a58..+0x3ac7, borrowed player table
    unsigned char m_pad3ac8[0x110];    // +0x3ac8..+0x3bd7
    MainSystemSub3BD8 m_sub3bd8;       // +0x3bd8
    unsigned char m_pad3be0[0xe58];    // +0x3be0..+0x4a37
    MainSystemHeapBuf m_buf4a38;       // +0x4a38
    unsigned char m_pad4a40[0x08];     // +0x4a40
    MainSystemHeapBuf m_buf4a48;       // +0x4a48
    unsigned char m_pad4a50[0x18];     // +0x4a50..+0x4a67
    ::HitCheckStage* m_stage4a68;      // +0x4a68
    void* m_db4a70;                   // borrowed, unidentified DB action service
    unsigned char m_pad4a78[0x08];     // +0x4a78
    ::HitCheckBattleState* m_state4a80;  // +0x4a80
    unsigned char m_pad4a88[0x70];     // +0x4a88..+0x4af7
    Mob* m_moving4af8;                 // +0x4af8, moves while the others stand still (GUESS: name)
    unsigned int m_moving4b00;         // +0x4b00, the same by player slot
    unsigned char m_pad4b04[0x04];
    float m_heldDamage4b08[14];        // +0x4b08, damage done to each fighter during the last frame (GUESS: name)
    MainSystemSub4B40 m_sub4b40;       // +0x4b40
    unsigned char m_pad4b48[0x138];    // +0x4b48..+0x4c7f
    MainSystemSub4C80 m_sub4c80;       // +0x4c80
    unsigned char m_pad4c88[0xf0];     // +0x4c88..+0x4d77
    MainSystemSub4D78 m_sub4d78;       // +0x4d78
    unsigned char m_pad4d80[0x48];     // +0x4d80..+0x4dc7
    MainSystemSub4DC8 m_sub4dc8;       // +0x4dc8
    unsigned char m_pad4dd0[0x2150];   // +0x4dd0..+0x6f1f
    int m_stage6f20;                  // +0x6f20, corroborated by StyleBattleSystem
    unsigned char m_pad6f24[0x14];    // +0x6f24..+0x6f37
    MainSystemSub58 m_sub6f38;         // +0x6f38
    unsigned char m_pad6f40[0x5c60];   // +0x6f40..+0xcb9f
    MainSystemSubCBA0 m_subcba0;       // +0xcba0
    unsigned char m_padcba8[0x30];     // +0xcba8..+0xcbd7
    MainSystemSubCBD8 m_subcbd8;       // +0xcbd8
    unsigned char m_padcbe0[0x538];    // +0xcbe0..+0xd117
    std::map<std::pair<int, int>, unsigned int> m_mapd118;  // +0xd118..+0xd127, frames since the attacks of two fighters met
    unsigned char m_padd128[0x4b8];    // +0xd128..+0xd5df
    MainSystemSubD5E0 m_subd5e0;       // +0xd5e0
    unsigned char m_padd5e8[0x1dd0];   // +0xd5e8..+0xf3b7
    MainSystemSubF3B8 m_subf3b8;       // +0xf3b8
};

}  // namespace Core
}  // namespace Battle
}  // namespace Game
}  // namespace XG
