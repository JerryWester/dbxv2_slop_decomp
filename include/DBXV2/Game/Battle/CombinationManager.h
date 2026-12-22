#pragma once
#include <string.h>
#include "Eva/EmMath.h"
#include "XG/Heap.h"
#include "XG/Monitor.h"
#include "XG/RingQueue.h"

// The combination attacks of the battle: one fighter offers a skill, a partner
// joins, and both hit the target. No RTTI; all names are GUESSES. Other sources
// still use partial views of this class (MainSystemSub4DC8, CombiController).

namespace XG { namespace Game { namespace Battle {

class Mob;
struct BcmEntry;
struct MobHitEntry;
struct CombiAnnounceNotification;

// What a record tells (CombinationRecord::m_kind46).
enum CombinationKind {
    COMBINATION_OFFER = 1,     // the owner hit the target and waits for a partner
    COMBINATION_END = 2,
    COMBINATION_START = 3,     // a partner hit the target as well
    COMBINATION_ANNOUNCE = 4,
    COMBINATION_BREAK = 5      // ends for everybody, at a wall or when a partner is lost
};

// A combination attack (0x98 bytes).
struct CombinationRecord {
    enum { kOwner, kTarget, kPartner, kPlayers };
    enum { kMembers = 5 };
    // The other fighters of the battle and what they are to the owner.
    struct Member {
        enum { kCanJoin = 0, kCannotJoin = 1, kOpponent = 2 };
        int m_index00;
        int m_state04;
        void Clear() { m_index00 = -1; m_state04 = -1; }
    };

    CombinationRecord() { Initialize(); }
    void Initialize() {
        memset(this, 0, sizeof(*this));
        m_id00 = -1;
        for (int i = 0; i < kPlayers; ++i) m_players04[i] = -1;
        m_attacker38 = -1;
        m_slot3a = -1;
        m_cast44 = -1;
        m_marker48 = -1;
        m_guard78 = -1;
        m_guard79 = -1;
        for (int i = 0; i < kMembers; ++i) m_members10[i].Clear();
        m_damageRate88 = 1.0f;
        m_partnerRate8c = 1.0f;
        m_charaRate90 = 1.0f;
        m_time94 = 0.0f;
    }

    Mob* GetPlayer(int index);  // 0x140107830 (0 owner, 1 target, 2 partner)
    Mob* GetMember(int index);  // 0x140107890

    int m_id00;
    int m_players04[kPlayers];  // kOwner, kTarget, kPartner
    Member m_members10[kMembers];
    short m_attacker38;
    short m_slot3a;          // skill slot of the owner
    int m_actionBase3c;      // first action of that slot
    int m_skill40;
    short m_cast44;          // quest cast value of the owner
    signed char m_kind46;    // CombinationKind
    unsigned char m_noHit47;
    short m_marker48;        // stage marker the target is taken to
    // The hit, from the MobHitEntry and the target.
    unsigned short m_code4a;
    short m_value4c;
    unsigned char m_pad4e[2];
    float m_value50;
    float m_value54;
    float m_value58;
    float m_value5c;
    float m_value60;
    float m_direction64[3];
    float m_frames70;
    unsigned int m_flags74;
    signed char m_guard78;   // links of the target, -1 for none
    signed char m_guard79;
    unsigned char m_breaks7a;
    unsigned char m_pad7b;
    float m_remoteFrames7c;
    float m_value80;
    float m_value84;
    float m_damageRate88;
    float m_partnerRate8c;
    float m_charaRate90;
    float m_time94;
};
static_assert(sizeof(CombinationRecord) == 0x98, "CombinationRecord size");

// The same record as it is sent.
struct CombinationPacketBody {
    void Initialize() {
        m_id00 = -1;
        m_owner04 = -1;
        m_target05 = -1;
        m_partner06 = -1;
        for (int i = 0; i < CombinationRecord::kMembers; ++i) m_indices07[i] = -1;
        for (int i = 0; i < CombinationRecord::kMembers; ++i) m_states0c[i] = -1;
        m_attacker11 = -1;
        m_slot12 = -1;
        m_actionBase14 = 0;
        m_skill16 = 0;
        m_cast18 = -1;
        m_kind1c = 0;
        m_noHit1d = 0;
        m_marker1e = -1;
        m_code20 = 0;
        m_value22 = 0;
        m_value24 = 0.0f;
        m_value28 = 0.0f;
        m_value2c = 0.0f;
        m_value30 = 0.0f;
        m_value34 = 0.0f;
        m_direction38[0] = 0.0f;
        m_direction38[1] = 0.0f;
        m_direction38[2] = 0.0f;
        m_frames44 = 0.0f;
        m_flags48 = 0;
        m_guard4c = -1;
        m_guard4d = -1;
        m_breaks4e = 0;
        m_remoteFrames50 = 0.0f;
        m_value54 = 0.0f;
        m_value58 = 0.0f;
        m_damageRate5c = 1.0f;
        m_partnerRate60 = 1.0f;
        m_charaRate64 = 1.0f;
    }

    int m_id00;
    signed char m_owner04;
    signed char m_target05;
    signed char m_partner06;
    signed char m_indices07[5];
    signed char m_states0c[5];
    signed char m_attacker11;
    signed char m_slot12;
    short m_actionBase14;
    short m_skill16;
    short m_cast18;
    short m_pad1a;
    signed char m_kind1c;
    unsigned char m_noHit1d;
    short m_marker1e;
    unsigned short m_code20;
    short m_value22;
    float m_value24;
    float m_value28;
    float m_value2c;
    float m_value30;
    float m_value34;
    float m_direction38[3];
    float m_frames44;
    unsigned int m_flags48;
    signed char m_guard4c;
    signed char m_guard4d;
    unsigned char m_breaks4e;
    float m_remoteFrames50;
    float m_value54;
    float m_value58;
    float m_damageRate5c;
    float m_partnerRate60;
    float m_charaRate64;
    float m_time68;
};
static_assert(sizeof(CombinationPacketBody) == 0x6c, "CombinationPacketBody size");

// A combination attack that runs.
struct CombinationEntry {
    CombinationEntry() {}
    explicit CombinationEntry(CombinationRecord record) { m_time9c = 0.0f; m_used98 = 1; m_record00 = record; }
    CombinationRecord m_record00;
    int m_used98;
    float m_time9c;
};
static_assert(sizeof(CombinationEntry) == 0xa0, "CombinationEntry size");

// A place of the stage a target can be taken to ("CMB_PNT_...").
struct CombinationMarker {
    CombinationMarker() {
        m_tried00 = 0;
        m_range04 = -1;
        m_index08 = -1;
        m_offset10 = Eva::EmMathConst::vW;
        m_position20 = Eva::EmMathConst::vW;
        m_direction30 = Eva::EmMathConst::vW;
        m_distance40 = 0.0f;
        m_angle44 = 3.402823466e+38f;
    }
    int m_tried00;
    int m_range04;           // 0 near, 1 middle, 2 far
    int m_index08;
    Eva::EmVector m_offset10;
    Eva::EmVector m_position20;
    Eva::EmVector m_direction30;
    float m_distance40;      // squared
    float m_angle44;         // from where the fighter looks, degrees
};
static_assert(sizeof(CombinationMarker) == 0x50, "CombinationMarker size");

class CombinationMarkerList {
public:
    ~CombinationMarkerList() {
        if (m_data00) HeapFree(m_data00);
    }
    void Grow(unsigned int capacity);  // 0x14014d490
    __forceinline void Add(const CombinationMarker& marker) {
        if (m_count0c == m_capacity08) Grow(m_capacity08 * 2);
        m_data00[m_count0c] = marker;
        ++m_count0c;
    }
    void Clear() { m_count0c = 0; }
    int Find(int range, int nearest) const;
    int FindNearest() const;

    CombinationMarker* m_data00;
    unsigned int m_capacity08;
    unsigned int m_count0c;
};

class CombinationManager {
public:
    ~CombinationManager();                                          // 0x14014bb60
    void AddStep(int step);                                         // 0x14014bbf0
    int Push(CombinationRecord* record, int keepId);                // 0x14014bc00
    void BreakAll(int hit);                                         // 0x14014c030
    void Notify(const CombiAnnounceNotification* notice);           // 0x14014c130
    int Apply(const CombinationRecord* record);                     // 0x14014c170
    void End(const CombinationRecord* record);                      // 0x14014c5f0
    int TakeDisconnected(int owner, CombinationRecord* out, int player);  // 0x14014c7c0
    int Judge(CombinationRecord* record, int player);               // 0x14014c9f0
    void Pack(const CombinationRecord* record, CombinationPacketBody* out);    // 0x14014cd10
    void Unpack(const CombinationPacketBody* body, CombinationRecord* out);    // 0x14014cef0
    int HasStep(int step);                                          // 0x14014d130
    int IsWaiting(Mob* mob);                                        // 0x14014d140
    int CanJoin(Mob* mob, Mob* attacker);                           // 0x14014d1a0
    int FindEntry(const CombinationRecord* record, unsigned int* out);  // 0x14014d220
    void Remove(const CombinationRecord* record);                   // 0x14014d410
    void Queue(const CombinationRecord* record);                    // 0x14014d480
    void Reset();                                                   // 0x14014d720
    void ReleaseCamera(Mob* mob);                                   // 0x14014d780
    void Forget(Mob* mob);                                          // 0x14014d7c0
    void Clear();                                                   // 0x14014daa0
    int FindMarker(Mob* mob, int ahead);                            // 0x14014db10
    void Send(int index, const CombinationRecord* record, int player);      // 0x14014e840
    void SendEnd(int index, const CombinationRecord* record, int player);   // 0x14014e980
    void Announce(int index, const CombinationRecord* record, int player);  // 0x14014ea40
    void SendDisconnect(int value, int player);                     // 0x14014eb00
    void Request(const CombinationRecord* record, int index, int player);   // 0x14014eb70
    void ReportWall(int index, const CombinationRecord* record, int player, int hit);  // 0x14014ecc0
    void SetCamera(Mob* mob, int focus, int owner, int partner, int target);  // 0x14014ed90
    int CreateStart(CombinationRecord* out, CombinationRecord* running, Mob* mob, Mob* attacker,
                    const MobHitEntry* hit);                        // 0x14014edf0
    int SetHit(CombinationRecord* out, Mob* owner, Mob* target, Mob* partner, const MobHitEntry* hit, int breaks);  // 0x14014f180
    int CreateOffer(CombinationRecord* out, Mob* mob, Mob* attacker, const BcmEntry* command, int slot,
                    const MobHitEntry* hit, int breaks);            // 0x14014f2c0
    void ReportArrival(const CombinationRecord* record);            // 0x14014f850
    void SetStarted();                                              // 0x14014f860

private:
    int FindStarted();

    int m_nextId00;
    int m_sequence04;
    RingQueue<CombinationRecord> m_queue08;     // answers to give out
    RingQueue<CombinationRecord> m_arrivals50;
    int m_focus98;                              // whom the camera looks at, -1 for nobody
    int m_steps9c;
    int m_starteda0;
    int m_pada4;
    RingQueue<CombinationEntry> m_entriesa8;    // what the host knows of
    CombinationMarkerList m_markersf0;
    Monitor m_monitor100;
};
static_assert(sizeof(CombinationManager) == 0x128, "CombinationManager size");

}}}  // namespace XG::Game::Battle
