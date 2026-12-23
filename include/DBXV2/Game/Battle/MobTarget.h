#pragma once
#include <stdexcept>  // std::string without <string>, see docs/matching_idioms.md
#include <vector>
#include "Eva/EmMath.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"

struct MobTargetModel;
struct MobTargetPad;

namespace XG {
namespace Game {
namespace Battle {

class Mob;

// Something with a position that the fighter aims at: an entry of the battle
// system's table at +0xd140 (GUESS).
struct MobPointSource {
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06(); virtual void vf07();
    virtual void vf08(); virtual void vf09(); virtual void vf10();
    virtual const Eva::EmVector* vf11();
    virtual void vf12(); virtual void vf13();
    virtual int vf14();  // it is there
};
// A marker of the stage, such as a gate (GUESS: names).
struct MobLockOnTarget {
    unsigned char m_pad00[0x20];
    int m_enabled20;
    unsigned char m_pad24[0x04];
    std::string m_name28;
    unsigned char m_pad48[0x0a];
    unsigned short m_flags52;  // bit 0 hides it
    unsigned char m_pad54[0x7c];
    Eva::EmVector m_posd0;
};
// An object of the quest (Quest::QuestObject; the calls are folded with others).
struct MobTargetObject {
    int sub_14021c260();                   // GetKind, 1 for a character
    const Eva::EmVector* sub_1403d0e40();  // GetPosition
    unsigned char m_pad00[0xc8];
    MobTargetModel* m_modelc8;      // of a character
};

// One thing to aim at (GUESS: names).
struct MobTargetEntry {
    enum Kind { kEnemy = 0, kAlly = 1, kMarker = 2, kObject = 3, kPoint = 4 };

    // The list uses the inline forms; everything else calls the functions.
    enum Inline { kInline };
    MobTargetEntry();  // 0x140112fc0
    explicit __forceinline MobTargetEntry(Inline)
        : m_kind00(-1), m_id04(-1), m_index08(-1), m_part0c(-1), m_mob10(nullptr), m_marker18(nullptr), m_object20(nullptr),
          m_point28(nullptr), m_used30(1) {}
    ~MobTargetEntry() { Clear(); }
    void Clear();                                                       // 0x140113110
    void SetPoint(MobPointSource* point, int part, int id, int index);  // 0x1401137b0
    void SetMarker(MobLockOnTarget* marker, int id, int index);         // 0x1401137e0
    void SetMob(Mob* mob, int id, int enemy, int part);                 // 0x140113800
    void SetObject(MobTargetObject* object, int id, int index);         // 0x140113830
    __forceinline void ClearInline() {
        m_kind00 = -1;
        m_id04 = -1;
        m_index08 = -1;
        m_part0c = -1;
        m_mob10 = nullptr;
        m_marker18 = nullptr;
        m_object20 = nullptr;
        m_point28 = nullptr;
        m_used30 = 0;
    }
    __forceinline void SetPointInline(MobPointSource* point, int part, int id, int index) {
        m_kind00 = kPoint;
        m_id04 = id;
        m_point28 = point;
        m_part0c = part;
        m_used30 = 1;
        m_index08 = index;
    }
    __forceinline void SetMarkerInline(MobLockOnTarget* marker, int id, int index) {
        m_kind00 = kMarker;
        m_id04 = id;
        m_marker18 = marker;
        m_used30 = 1;
        m_index08 = index;
    }
    __forceinline void SetMobInline(Mob* mob, int id, int enemy, int part) {
        m_kind00 = kAlly;
        if (enemy != 0) {
            m_kind00 = kEnemy;
        }
        m_id04 = id;
        m_mob10 = mob;
        m_part0c = part;
        m_used30 = 1;
    }
    __forceinline void SetObjectInline(MobTargetObject* object, int id, int index) {
        m_kind00 = kObject;
        m_id04 = id;
        m_object20 = object;
        m_used30 = 1;
        m_index08 = index;
    }
    Eva::EmVector GetPos() const;                                       // 0x1401131b0

    int m_kind00;
    int m_id04;     // place in the list
    int m_index08;  // of the marker or object
    int m_part0c;   // part of the fighter, -1 for the whole
    Mob* m_mob10;
    MobLockOnTarget* m_marker18;
    MobTargetObject* m_object20;
    MobPointSource* m_point28;
    int m_used30;
};
static_assert(sizeof(MobTargetEntry) == 0x38, "entry stride");

// What can be aimed at. The entries stay allocated between searches (GUESS: names).
class MobTargetList {
public:
    explicit MobTargetList(int size);  // 0x140112f80
    ~MobTargetList();                  // 0x140112ff0
    void Reset();                      // 0x1401132f0
    void ResetInline();
    int GetCount() const;              // 0x1401131a0
    MobTargetEntry* Get(int index);    // 0x140113140
    void AddPoint(MobPointSource* point, int part, int index);  // 0x140113370
    void AddMarker(MobLockOnTarget* marker, int index);         // 0x140113480
    void AddMob(Mob* mob, int enemy, int part);                 // 0x140113580
    void AddObject(MobTargetObject* object, int index);         // 0x1401136b0

private:
    std::vector<MobTargetEntry> m_entries00;
    int m_size18;
    int m_count1c;
};

// The parts of a fighter that can be aimed at, the last one first (GUESS: names).
struct MobPartRing {
    void Resize(int capacity);  // 0x14010f990
    int* m_data00;
    unsigned int m_capacity08;
    unsigned int m_count0c;
    unsigned int m_last10;
    unsigned int m_next14;
    int m_powerOfTwo18;
};
struct MobPartQueue {
    MobPartQueue() : m_lock20(0) {
        m_ring00.m_data00 = static_cast<int*>(::operator new[](0x40, nullptr, -1, nullptr));
        m_ring00.m_capacity08 = 0x10;
        m_ring00.m_count0c = 0;
        m_ring00.m_last10 = 0xf;
        m_ring00.m_next14 = 0;
        m_ring00.m_powerOfTwo18 = 1;
    }
    ~MobPartQueue() {
        if (m_ring00.m_data00 != nullptr) {
            HeapFree(m_ring00.m_data00);
        }
    }
    unsigned int Wrap(unsigned int place) const {
        return m_ring00.m_powerOfTwo18 != 0 ? place & (m_ring00.m_capacity08 - 1) : place % m_ring00.m_capacity08;
    }
    void Push(int part);
    int Get(int index) const;
    MobPartRing m_ring00;
    XG::Monitor m_lock20;
};

// What a fighter aims at, and how it finds the next one: Mob +0x1fd0 (GUESS: names).
class MobTarget {
public:
    struct Marker {
        MobLockOnTarget* m_marker00;
        int m_index08;
    };
    // Asks for a target for a while, until it can be had.
    struct Request {
        int m_kind00;  // 2 a marker, 4 a point, 5 a fighter
        int m_index04;
        float m_time08;
    };

    MobTarget();
    ~MobTarget();                    // 0x1400bffc0
    Eva::EmVector GetMarkerDir();    // 0x14010e760, from the owner
    Eva::EmVector GetOwnMarkerPos();  // 0x14010e870
    Eva::EmVector GetBodyPos();      // 0x14010e900, of the fighter aimed at
    Eva::EmVector GetFootPos();      // 0x14010ea70, at the height of the owner's own
    Eva::EmVector GetObjectDir();    // 0x14010ec60
    Eva::EmVector GetPointDir();     // 0x14010ed60
    float GetRange();                // 0x14010ee70
    Eva::EmVector GetPos();          // 0x14010eef0
    int GetKind();                   // 0x14010f130, -1 for none
    int GetPartOf(const Mob* mob, int index) const;  // 0x14010f190
    int GetPart() const;             // 0x14010f1f0
    MobLockOnTarget* GetMarker() const;  // 0x14010f260
    Eva::EmVector GetMarkerPos();    // 0x14010f2d0
    MobTargetObject* GetQuestObject();    // 0x14010f310
    Eva::EmVector GetObjectPos();    // 0x14010f360
    MobPointSource* GetPoint();      // 0x14010f420
    int GetPointIndex();             // 0x14010f430
    Eva::EmVector GetPointPos();     // 0x14010f440
    int IsGateInView();              // 0x14010f490
    void Focus(int kind, int index, float time);  // 0x14010f670
    void Reset();                    // 0x14010f740
    void Forget(Mob* mob);           // 0x14010f900
    void ClearMarkers();             // 0x14010f940
    void SetParts(const int* parts, int count);  // 0x14010fad0
    void Update();                   // 0x14010fba0
    void Clear();                    // 0x140110e60, forgets the target
    // Inlined into Mob::vf43; the two early returns keep the bounds unfused.
    Mob* GetTarget() const {
        if (m_target_mode164 >= 2) {
            return nullptr;
        }
        if (m_target_mode164 < 0) {
            return nullptr;
        }
        return m_target050;
    }

    int CheckLost();                 // 0x14010fca0
    void UpdateButton();             // 0x1401101d0
    int IsSame(const MobTargetEntry* a, const MobTargetEntry* b) const;  // 0x1401103e0
    MobTargetEntry* UpdateCurrent();  // 0x140110450
    MobTargetEntry* GetNearer(MobTargetEntry* a, MobTargetEntry* b);  // 0x140110580
    int IsOnScreen(MobTargetEntry* entry);        // 0x140110640
    int Select(int places, int kinds, int quiet);  // 0x140110850
    MobTargetEntry* SelectByStick(const Eva::EmVector* stick);  // 0x140110e90
    void SetTarget(const MobTargetEntry* entry);  // 0x140111470
    int CollectMarkers();            // 0x140111530
    void Collect();                  // 0x1401118c0
    void PlayEffect();               // 0x140112050
    void UpdateSeen();               // 0x1401121a0
    void Search();                   // 0x1401123c0
    void ApplyRequests();            // 0x140112900

    // Out of Mob, for this unit.
    static const Eva::EmVector& Center(const Mob* mob);
    static MobTargetPad* PadOf(Mob* mob);
    static bool IsDowned(const Mob* mob);
    static int IsLockOnPressed(Mob* owner);
    static float StickLengthSquared(Mob* owner);
    Eva::EmVector GetMarkerPosInline() const;
    MobTargetObject* GetQuestObjectInline();
    Eva::EmVector GetObjectPosInline();
    Eva::EmVector GetOwnMarkerPosInline() const;
    Eva::EmVector GetOwnObjectPosInline() const;
    Eva::EmVector GetOwnPointPosInline() const;
    int IsSameInline(const MobTargetEntry* a, const MobTargetEntry* b) const;
    void ClearInline();
    void ClearMarkersInline();
    void SetTargetInline(const MobTargetEntry* entry);
    float GetRangeInline() const;
    MobLockOnTarget* GetMarkerInline() const;
    static int PartOf(const Mob* mob, int index);

    int HasFighter() const { return static_cast<unsigned int>(m_target_mode164) <= 1 && m_target050 != nullptr; }
    Eva::EmVector& Pos080() { return *reinterpret_cast<Eva::EmVector*>(m_pos080); }
    __forceinline int HasAny() { return HasFighter() || GetMarker() != nullptr || GetQuestObjectInline() != nullptr || m_point060 != nullptr; }

    Mob* m_owner000;
    MobPartQueue m_parts008;    // of the owner, for the others to aim at
    Mob* m_target050;           // +0x050 (Mob +0x2020), read by vf43 while +0x164 is 0 or 1
    int m_part058;              // +0x058 (Mob +0x2028)
    MobPointSource* m_point060;  // +0x060 (Mob +0x2030)
    int m_pointIndex068;        // +0x068
    Mob* m_mob070;              // +0x070
    unsigned char m_pad078[0x08];
    float m_pos080[4];          // +0x080, a vector; as an EmVector it would align the class to 16
    unsigned int m_seen090;     // +0x090 (Mob +0x2060), bit per fighter
    int m_value094;             // +0x094
    unsigned int m_value098;    // +0x098 (Mob +0x2068)
    unsigned int m_unseenFrames09c[14];  // +0x09c, per fighter
    int m_value0d4;             // +0x0d4
    int m_value0d8;             // +0x0d8 (Mob +0x20a8), the marker aimed at; given to SetTargetSlot
    int m_objectIndex0dc;       // +0x0dc
    std::vector<Marker> m_markers0e0;           // +0x0e0, in range
    std::vector<MobTargetObject*> m_objects0f8;  // +0x0f8
    std::vector<Mob*> m_near110;                // +0x110, fighters of the other side in range
    int m_frames128;            // +0x128, counts to 60
    int m_values12c[14];        // +0x12c
    int m_target_mode164;       // +0x164 (Mob +0x2134), MobTargetEntry::Kind, -1 for none
    int m_pressed168;           // +0x168, the lock-on button
    int m_stickFree16c;         // +0x16c, the stick was let go, so that it picks again
    int m_value170;             // +0x170 (Mob +0x2140), locked on
    int m_value174;             // +0x174 (Mob +0x2144), locked on in this frame
    MobTargetEntry m_current178;  // +0x178
    MobTargetList m_list1b0;    // +0x1b0
    int m_reviving1d0;          // +0x1d0, steps while the fighter aimed at is down
    int m_input1d4;             // +0x1d4
    int m_forAction1d8;         // +0x1d8, an action picked the target
    int m_stick1dc;             // +0x1dc
    float m_range1e0;           // +0x1e0
    std::vector<Request> m_requests1e8;  // +0x1e8
    XG::Monitor m_lock200;      // +0x200
    int m_button228;            // +0x228
};
static_assert(sizeof(MobTarget) == 0x230, "MobTarget size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
