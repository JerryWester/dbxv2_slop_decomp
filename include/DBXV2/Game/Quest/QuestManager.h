#pragma once
#include "Eva/EmRandom.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"
#include "XG/Singleton.h"
#include <list>
#include <memory>
#include <string>
#include <vector>

namespace XG {
namespace Game {
namespace Quest {
namespace Cast { class EventCast; }
class CastConductor;
class QuestObjectPlacer;
struct QuestNetwork;
struct QuestStep;

// A pointer list; the inline constructor allocates the head node through
// the shared pointer-list _Buynode0 (sub_140047200).
struct QuestMgrList08 {
    ~QuestMgrList08();  // sub_140046b10 (0x10B)
    void Clear();       // sub_140153b80
    std::list<void*> m_list;
};

class QuestListenerBase08 {
public:
    QuestListenerBase08() : m_flag(1) {}
    ~QuestListenerBase08() { m_list.Clear(); }
    QuestMgrList08 m_list;  // +0x00 (QuestManager +0x08)
    int m_flag;             // +0x10 (QuestManager +0x18)
};

struct QuestMgrSub41A50 {
    QuestMgrSub41A50() {
        m_size = 0;
        m_capacity = 0xf;
        m_buffer[0] = '\0';
    }
    ~QuestMgrSub41A50();  // sub_140041a50 (std::string storage release)
    char m_buffer[0x10];
    unsigned __int64 m_size;
    unsigned __int64 m_capacity;
    unsigned char m_unknown20[0x10];
};

// 0xe0-byte quest slot record. The inline constructor clears a few fields
// and its string; Reset (sub_1402040f0) sets the rest.
struct QuestSlotObj {
    QuestSlotObj() : m_unknown7c(0), m_unknown80(0), m_unknown84(0) { Reset(); }
    void Reset() noexcept;  // sub_1402040f0
    QuestSlotObj& operator=(const QuestSlotObj& other);  // sub_1405e1fd0
    unsigned char m_pad00[0x20];
    short m_unknown20;          // +0x20, 800 for the entries at +0x540
    unsigned char m_pad22[0xe];
    short m_unknown30;          // +0x30, the same
    unsigned char m_pad32[0x4a];
    int m_unknown7c;            // +0x7c
    int m_unknown80;            // +0x80
    int m_unknown84;            // +0x84
    unsigned char m_pad88[0x8];
    int m_id90;                 // +0x90
    unsigned char m_pad94[0x1c];
    QuestMgrSub41A50 m_sub_b0;  // +0xb0
};
static_assert(sizeof(QuestSlotObj) == 0xe0, "observed slot allocation");

struct QuestSlotEntry {
    QuestSlotEntry() : ptr(nullptr), unk08(-1), unk10(0) {}
    QuestSlotObj* ptr;
    __int64 unk08;
    int unk10;
};

// std::vector<void*> storage with out-of-line fill constructor and
// destructor instantiations.
struct QuestMgrSub70770 {
    QuestMgrSub70770() : m_begin(nullptr), m_end(nullptr), m_capacity(nullptr) {}
    QuestMgrSub70770(unsigned __int64 count, void* const& value,
                     const std::allocator<void*>& allocator = std::allocator<void*>());  // 0x140774fe0
    ~QuestMgrSub70770();  // sub_140070770 (0x18B)
    void** m_begin;
    void** m_end;
    void** m_capacity;
};

struct QuestMgrSub6BCFE0 {
    QuestMgrSub6BCFE0() : m_ptr(nullptr) {}
    ~QuestMgrSub6BCFE0();  // sub_1406bcfe0
    void* m_ptr;
};

struct QuestZero8 {
    QuestZero8() : m_value(nullptr) {}
    void* m_value;
};

// GUESS: a type of its own, because the constructor builds it through its address.
struct QuestSoundState {
    QuestSoundState() : m_monitor00(0), m_sound28(nullptr), m_unknown30(0) {}

    XG::Monitor m_monitor00;
    void* m_sound28;
    short m_unknown30;
};

class QuestManager : public QuestListenerBase08, public Singleton<QuestManager> {
public:
    QuestManager();
    virtual ~QuestManager();
    void Finalize();  // sub_14080d4d0
    void SetMode(int mode);  // sub_14080be60
    // Opens or closes the warp gate between two stages, with a demo if it is
    // on the current stage. 0 if there is no such stage. GUESS: names.
    int SetGate(int stage, int target, int open, int demo, int message);  // 0x140810c10
    void SetFlag2000();                                // 0x140810eb0
    int UpdateStep();                                  // 0x140810f50
    void StartListed();                                // 0x140812370
    void SetMobFlag4(int team, int is_off);            // 0x1408123b0
    void SetFlag(unsigned __int64 flag, int on);       // 0x140812590
    void SetObjectScale(int team, int slot);           // 0x1408125c0
    void ShowStageParts(int value);                    // 0x140812670
    void SetFadeAlpha(float alpha);                    // 0x140812690
    void SetFadeSubScene(unsigned int sub_scene);      // 0x1408126b0
    void SetPreviews(const QuestSlotObj* entry);       // 0x1408126d0
    void SetMember(int index, const QuestSlotObj* entry);  // 0x1408128d0
    void SetMemberUser(int index, __int64 user);       // 0x140812940
    void RefreshServices(int kind);                    // 0x140812960
    void SetList(int kind, std::vector<int> quests);   // 0x140812a00
    int NextListed();                                  // 0x140812a50
    void SetAreaLeader(int area, int slot);            // 0x140812b00
    void OnAreaChange(Cast::EventCast* cast, int master, int old);  // 0x140812b20
    void CallCastSlot4();                              // 0x1408138a0
    void UnmarkStage(int stage);                       // 0x1408138c0

    Cast::EventCast* FindCast(int id);                 // 0x14006a7a0
    void StartQuest(int kind, int quest, int value);   // 0x140811880, not read

private:
    // Members that the constructor clears as one array.
    QuestObjectPlacer* GetPlacer() { return static_cast<QuestObjectPlacer*>(m_zero8f8[5].m_value); }  // +0x920
    QuestNetwork* GetNetwork() { return static_cast<QuestNetwork*>(m_zero8f8[7].m_value); }           // +0x930
    CastConductor* GetCasts() { return static_cast<CastConductor*>(m_zero8f8[13].m_value); }          // +0x960
    QuestStep* GetStep() { return static_cast<QuestStep*>(m_zero8f8[14].m_value); }                   // +0x968

    QuestMgrSub70770 m_sub20;          // +0x20..+0x37 (19 entries)
    QuestMgrSub70770 m_sub38;          // +0x38..+0x4f (2 entries)
    QuestMgrSub70770 m_sub50;          // +0x50..+0x67 (4 entries)
    QuestMgrSub70770 m_sub68;          // +0x68..+0x7f (3 entries)
    QuestMgrSub6BCFE0 m_sub80;         // +0x80
    void* m_unk88;                     // +0x88
    void* m_unk90;                     // +0x90
    void* m_unk98;                     // +0x98
    void* m_unka0;                     // +0xa0
    __int64 m_unka8;                   // +0xa8
    void* m_unkb0;                     // +0xb0
    void* m_unkb8;                     // +0xb8
    short m_unkc0;                     // +0xc0
    unsigned __int64 m_flagsc8;        // +0xc8
    void* m_unkd0;                     // +0xd0
    unsigned char m_padd8[0x300];      // +0xd8..+0x3d7
    int m_unk3d8;                      // +0x3d8
    int m_waiting3dc;                  // +0x3dc
    int m_unk3e0;                      // +0x3e0
    int m_unk3e4;                      // +0x3e4
    int m_unk3e8;                      // +0x3e8
    unsigned char m_pad3ec[0x3c];      // +0x3ec..+0x427
    std::vector<int> m_marked428;      // +0x428..+0x43f, marked stages
    void* m_unk440;                    // +0x440
    int m_unk448;                      // +0x448
    int m_ids44c[3];                   // +0x44c..+0x457
    int m_ids458[4];                   // +0x458..+0x467 (three used)
    void* m_unk468;                    // +0x468
    int m_listKind470;                 // +0x470
    int m_listIndex474;                // +0x474
    std::vector<int> m_list478;        // +0x478..+0x48f, quests to be played one after the other. GUESS
    int m_unk490;                      // +0x490
    QuestSlotEntry m_slots498[7];      // +0x498..+0x53f
    QuestSlotEntry m_slots540[2];      // +0x540..+0x56f
    QuestSlotEntry m_slots570[20];     // +0x570..+0x74f
    Eva::EmRandom m_random;            // +0x750..+0x75f
    void* m_ptrs760[50];               // +0x760..+0x8ef (cleared in the body)
    int m_unk8f0;                      // +0x8f0
    QuestZero8 m_zero8f8[21];          // +0x8f8..+0x99f
    unsigned char m_pad9a0[0x08];      // +0x9a0
    QuestZero8 m_zero9a8[6];           // +0x9a8..+0x9d7
    unsigned char m_pad9d8[0x18];      // +0x9d8
    QuestZero8 m_zero9f0[8];           // +0x9f0..+0xa2f
    QuestSlotObj m_slota30;            // +0xa30..+0xb0f
    QuestMgrSub70770 m_subb10;         // +0xb10..+0xb27
    QuestMgrSub70770 m_subb28;         // +0xb28..+0xb3f
    QuestMgrSub70770 m_subb40;         // +0xb40..+0xb57
    QuestMgrSub70770 m_subb58;         // +0xb58..+0xb6f
    void* m_unkb70;                    // +0xb70
    QuestSoundState m_soundb78;        // +0xb78..+0xbaf
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
