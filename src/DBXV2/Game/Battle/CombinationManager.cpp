#include "Game/Battle/CombinationManager.h"
#include "Game/Battle/CPacketSystemCombiNetDisconnectReq.h"
#include "Game/Battle/CPacketSystemCombination.h"
#include "Game/Battle/CameraManager.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobStateUtil.h"
#include <math.h>
#include <regex>
#include <string>
#include <vector>

namespace XG { namespace Game { namespace Battle {

// Partial views of other classes; names are GUESSES.
struct CombinationStagePoint {
    unsigned char unk00[0x28];
    std::string m_name28;
};
struct CombinationStage {
    CombinationStagePoint* GetPoint(int index);  // 0x140345d00
    int GetPointCount() const { return static_cast<int>(m_points270.size()); }

    unsigned char unk000[0x270];
    std::vector<void*> m_points270;
};
struct CombinationLocalContext {
    int GetIndex();  // 0x140092050
    int IsHost();    // 0x1400928f0
};
// The custom skills and presets the fighters chose.
struct CombinationChoice {
    unsigned char unk000[0x1d4];
    unsigned short m_preset1d4;
    unsigned char unk1d6[0x1f0 - 0x1d6];
};
struct CombinationBattle {
    enum { kMobs = 14 };
    int IsQuestMode();                       // 0x140086cb0
    int CanTakePart(int index, int other);   // 0x140156210
    int AreAllies(int index, int other);     // 0x140156480
    Mob* GetLocalMob();                      // 0x14014d100
    Mob* GetMob(int index) {
        if (static_cast<unsigned int>(index) >= kMobs) return nullptr;
        return m_mobs3a58[index];
    }
    __forceinline Mob* GetLocalMobInline() { return GetMob(m_local7c.GetIndex()); }

    union {
        struct {
            unsigned char unk0000[0x7c];
            CombinationLocalContext m_local7c;
        };
        CombinationChoice m_choices0000[1];
    };
    unsigned char unk0200[0x3970 - 0x1f0];
    CombinationStage* m_stage3970;
    unsigned char unk3978[0x3a58 - 0x3978];
    Mob* m_mobs3a58[kMobs];
    unsigned char unk3ac8[0x4dc8 - 0x3ac8];
    CombinationManager m_combination4dc8;
};
static_assert(offsetof(CombinationBattle, m_combination4dc8) == 0x4dc8, "CombinationBattle size");
static inline CombinationBattle* GetBattle() { return reinterpret_cast<CombinationBattle*>(g_1415681c0); }

struct CombinationQuest {
    virtual void v00();
};
struct CombinationQuestSystem {
    unsigned char unk000[0xa08];
    CombinationQuest* m_questa08;
};
extern CombinationQuestSystem* g_1415681b8;

struct CombinationNet {
    void Send(NetPacketBase* packet, int target, int reliable);  // 0x1401fdee0
};
extern CombinationNet* g_14157f0b0;

// The skills of the battle (file 2).
struct CombinationSkillEntry {
    unsigned char unk00[8];
    short m_id08;
    unsigned char unk0a[0xa0 - 0x0a];
    short m_partnersa0[8];        // characters that can join
    short m_charab0;              // character the skill belongs to
    unsigned char unkb2[2];
};
static_assert(sizeof(CombinationSkillEntry) == 0xb4, "CombinationSkillEntry size");
struct CombinationSkillFile {
    __forceinline const CombinationSkillEntry* Find(short id) const {
        const CombinationSkillEntry* entries =
            reinterpret_cast<const CombinationSkillEntry*>(reinterpret_cast<const char*>(this) + m_offset10);
        for (int i = 0; i < m_count08; ++i) {
            if (entries[i].m_id08 == id) return &entries[i];
        }
        return nullptr;
    }
    unsigned char unk00[8];
    short m_count08;
    unsigned char unk0a[6];
    unsigned int m_offset10;
};
// The skills of each character, costume and preset (file 3).
struct CombinationSetEntry {
    unsigned short m_chara00;
    unsigned short m_costume02;
    unsigned short m_preset04;
    short m_skills06[3];
};
struct CombinationSetFile {
    __forceinline const CombinationSetEntry* Find(unsigned short chara, unsigned short costume, unsigned short preset) const {
        const CombinationSetEntry* entries =
            reinterpret_cast<const CombinationSetEntry*>(reinterpret_cast<const char*>(this) + m_offset08);
        for (int i = 0; i < m_count06; ++i) {
            if (entries[i].m_chara00 == chara && entries[i].m_costume02 == costume && entries[i].m_preset04 == preset) {
                return &entries[i];
            }
        }
        return nullptr;
    }
    unsigned char unk00[6];
    short m_count06;
    unsigned int m_offset08;
};
struct CombinationFiles {
    const void* GetData(int index);  // 0x140113d60
};
extern CombinationFiles* g_141568238;

// What a fighter does in a combination attack, at Mob +0xb10.
struct CombinationPart {
    void Leave();                                             // 0x1401067d0
    int GetSkillId(int slot);                                 // 0x140107380
    Mob* GetOwner();                                          // 0x140107470
    CombinationRecord* GetRecord();                           // 0x1401074d0
    Mob* GetTarget();                                         // 0x1401074e0
    void BreakMember(const CombinationRecord* record);        // 0x1401078c0
    void EndOffer(const CombinationRecord* record, int joined);     // 0x1401078f0
    void EndOpponent(const CombinationRecord* record, int joined);  // 0x140107930
    void ShowOffer(const CombinationRecord* record);          // 0x140107940
    void ShowOpponent(const CombinationRecord* record);       // 0x140107a60
    void End(const CombinationRecord* record);                // 0x140107b70
    void BeginOwner(const CombinationRecord* record);         // 0x140107cf0
    void BeginTarget(const CombinationRecord* record);        // 0x140107f90
    void Start(const CombinationRecord* record);              // 0x140108210
    void Break(const CombinationRecord* record);              // 0x1401083d0
    int IsFree();                                             // 0x140108610
    int KnowsPartner(int slot, Mob* mob);                     // 0x1401086d0
    int Has(const CombinationRecord* record);                 // 0x1401087f0
    int HasPartnerSkill();                                    // 0x140108a90
    void Reset();                                             // 0x140108e10
    void SetResult(int started, short cast);                  // 0x1401099d0

    unsigned char unk000[0x1b8];
    int m_broken1b8;
};
struct CombinationMob {
    unsigned char unk0000[0x44];
    int m_index44;
    unsigned char unk0048[0xb0 - 0x48];
    MobStatsB0 m_statsb0;
    unsigned char unk03f0[0xa20 - 0x3f0];
    void* m_targeta20;
    unsigned char unk0a28[0xb10 - 0xa28];
    CombinationPart m_partb10;
    unsigned char unk0ccc[0x15c0 - 0xccc];
    int m_state15c0;
    unsigned char unk15c4[0x1d70 - 0x15c4];
    Eva::EmVector m_hitDir1d70;
    unsigned char unk1d80[0x1e20 - 0x1d80];
    Mob* m_links1e20[2];
};
static_assert(offsetof(CombinationMob, m_partb10) == 0xb10, "CombinationMob::m_partb10");
static_assert(offsetof(CombinationMob, m_state15c0) == 0x15c0, "CombinationMob::m_state15c0");
static inline CombinationMob* CombiView(Mob* mob) { return reinterpret_cast<CombinationMob*>(mob); }
static inline CombinationPart* Part(Mob* mob) { return &CombiView(mob)->m_partb10; }
static inline int CallMob(Mob* mob, int slot) {
    typedef int(__fastcall * Function)(Mob*);
    return reinterpret_cast<Function>((*reinterpret_cast<void***>(mob))[slot])(mob);
}

int MobGetFormKind(Mob* mob);      // Mob::GetFormKind, which is private
int GetCharaIndex(int chara);      // 0x1404c14e0
int GetCharaRank(int index);       // 0x1404c1580
void* sub_140279a10(const char* name, CombinationStage* stage, Eva::EmVector* position, Eva::EmVector* direction);
void* sub_1408147f0(Mob* mob);     // quest object of the fighter
int sub_140815700();
extern int g_14157f99c[9];         // first action of each skill slot

struct CombinationHitBody {
    CombinationHitBody() { Reset(); }
    void Reset() {
        m_body00 = 0xffffff;
        m_key04 = 0xffff;
        m_part08 = 0xffffffff;
        m_surface0c = 0;
        m_shape10 = -1;
        m_object18 = nullptr;
    }
    unsigned int m_body00;
    unsigned short m_key04;
    unsigned int m_part08;
    int m_surface0c;
    int m_shape10;
    void* m_object18;
};
struct CombinationRayHit {
    CombinationRayHit() : m_unk68(nullptr) {
        m_position00.v = _mm_setzero_ps();
        m_normal10.v = _mm_setzero_ps();
        m_fraction20 = 3.40282e+38f;
        m_bodies28[0].Reset();
        m_bodies28[1].Reset();
    }
    Eva::EmVector m_position00;
    Eva::EmVector m_normal10;
    float m_fraction20;
    CombinationHitBody m_bodies28[2];
    void* m_unk68;
};
int sub_1401441f0(const Eva::EmVector* from, const Eva::EmVector* to, int mask, Eva::EmVector* hit, void* out, void* arg6);

// Payload of CPacketSystemCombiNetDisconnectReq.
struct CombinationDisconnectData {
    CombinationDisconnectData() {
        memset(this, 0, sizeof(*this));
        m_type00 = 0x65;
    }
    unsigned char m_type00;
    unsigned char m_unk01;
    signed char m_player02;
    unsigned char m_unk03;
    int m_sequence04;
    short m_value08;
    short m_pad0a;
};
// Payload of CPacketSystemCombinationReq.
struct CombinationRequestData {
    CombinationRequestData() {
        memset(this, 0, sizeof(*this));
        m_type00 = 0x60;
        m_body08.Initialize();
        m_cast74 = -1;
        m_player76 = -1;
    }
    unsigned char m_type00;
    unsigned char m_unk01;
    signed char m_index02;
    unsigned char m_unk03;
    int m_sequence04;
    CombinationPacketBody m_body08;
    short m_cast74;
    short m_player76;
    int m_unk78;
};
static_assert(sizeof(CombinationRequestData) == 0x7c, "CombinationRequestData size");

CombinationManager::~CombinationManager() {}

void CombinationManager::AddStep(int step) { m_steps9c |= step; }

int CombinationManager::Push(CombinationRecord* record, int keepId) {
    if (!keepId && record->m_id00 >= 0) return 0;
    for (unsigned int i = 0; i < m_entriesa8.GetCount(); ++i) {
        if (!m_entriesa8.Entry(i).m_used98) continue;
        const int owner = m_entriesa8.Entry(i).m_record00.m_players04[CombinationRecord::kOwner];
        const int target = m_entriesa8.Entry(i).m_record00.m_players04[CombinationRecord::kTarget];
        const short cast = m_entriesa8.Entry(i).m_record00.m_cast44;
        if (owner == record->m_players04[CombinationRecord::kOwner] && target == record->m_players04[CombinationRecord::kTarget] && cast == record->m_cast44) return 0;
    }
    // Nobody can be in two combinations at once.
    for (unsigned int i = 0; i < m_entriesa8.GetCount(); ++i) {
        if (!m_entriesa8.Entry(i).m_used98) continue;
        for (int k = 0; k < CombinationRecord::kPlayers; ++k) {
            const int player = m_entriesa8.Entry(i).m_record00.m_players04[k];
            const short cast = m_entriesa8.Entry(i).m_record00.m_cast44;
            if (player == -1) continue;
            const short own = record->m_cast44;
            for (int n = 0; n < CombinationRecord::kPlayers; ++n) {
                const int other = record->m_players04[n];
                if (other != -1 && player == other && cast == own) return 0;
            }
        }
    }
    if (!keepId) {
        record->m_id00 = m_nextId00;
        if (++m_nextId00 < 0) m_nextId00 = 0;
    }
    CombinationEntry entry(*record);
    m_entriesa8.Push(entry);
    return 1;
}

void CombinationManager::BreakAll(int hit) {
    CombinationBattle* battle = GetBattle();
    for (int i = 0; i < CombinationBattle::kMobs; ++i) {
        Mob* mob = battle->GetMob(i);
        if (!mob || !MobStateUtil::IsInCombi(mob)) continue;
        CombinationRecord* record = Part(mob)->GetRecord();
        Mob* owner = record->GetPlayer(0);
        if (!owner || CombiView(owner)->m_index44 != CombiView(mob)->m_index44) continue;
        if (MobStateUtil::IsInCombiStart(mob) || MobStateUtil::IsInCombiSkill(mob)) {
            battle->m_combination4dc8.ReportWall(CombiView(mob)->m_index44, record, CombiView(owner)->m_index44, hit);
            Part(mob)->m_broken1b8 = 1;
        }
        Part(mob)->Leave();
    }
}

struct CombiAnnounceNotification {
    Mob* m_mob00;
};
void ForwardAnnounce(CombinationPart* part, const CombiAnnounceNotification* notice);  // 0x140108e10 + ...

void CombinationManager::Notify(const CombiAnnounceNotification* notice) {
    Mob* sender = notice->m_mob00;
    if (!sender) return;
    if (static_cast<unsigned int>(CombiView(sender)->m_index44) > 13) return;
    Mob* mob = GetBattle()->GetMob(CombiView(sender)->m_index44);
    if (mob) ForwardAnnounce(Part(mob), notice);
}

int CombinationManager::Apply(const CombinationRecord* constRecord) {
    CombinationRecord* record = const_cast<CombinationRecord*>(constRecord);
    CombinationBattle* battle = GetBattle();
    int valid = 1;
    switch (record->m_kind46) {
    case COMBINATION_OFFER: {
        Mob* owner = record->GetPlayer(0);
        if (!owner || MobStateUtil::IsInCombiSkill(owner) == 1) { valid = 0; break; }
        Mob* target = record->GetPlayer(1);
        if (!target || (MobStateUtil::IsInCombiSkill(target) == 1 && !Part(target)->IsFree())) { valid = 0; break; }
        break;
    }
    case COMBINATION_END:
        valid = 1;
        break;
    case COMBINATION_START: {
        Mob* owner = record->GetPlayer(0);
        if (!owner || !Part(owner)->Has(record)) { valid = 0; break; }
        Mob* target = record->GetPlayer(1);
        if (!target || !Part(target)->Has(record)) { valid = 0; break; }
        Mob* partner = record->GetPlayer(2);
        if (!partner || MobStateUtil::IsInCombiSkill(partner) == 1) { valid = 0; break; }
        break;
    }
    case COMBINATION_ANNOUNCE:
        break;
    case COMBINATION_BREAK:
        break;
    default:
        break;
    }
    if (!valid) {
        Mob* local = battle->GetLocalMobInline();
        if ((!local || local->GetQuestCastValue() == record->m_cast44) && record->m_kind46 == COMBINATION_OFFER) {
            local = battle->GetLocalMobInline();
            if (local) SendEnd(record->m_players04[CombinationRecord::kOwner], record, CombiView(local)->m_index44);
        }
        return 0;
    }
    switch (record->m_kind46) {
    case COMBINATION_OFFER:
        for (int i = 0; i < CombinationRecord::kPlayers; ++i) {
            Mob* mob = record->GetPlayer(i);
            if (!mob) continue;
            switch (i) {
            case 0:
                Part(mob)->BeginOwner(record);
                break;
            case 1:
                Part(mob)->BeginTarget(record);
                break;
            }
        }
        for (int i = 0; i < CombinationRecord::kMembers; ++i) {
            Mob* mob = record->GetMember(i);
            if (!mob) continue;
            switch (record->m_members10[i].m_state04) {
            case CombinationRecord::Member::kCanJoin:
                Part(mob)->ShowOffer(record);
                break;
            case CombinationRecord::Member::kOpponent:
                Part(mob)->ShowOpponent(record);
                break;
            }
        }
        break;
    case COMBINATION_END:
        End(record);
        break;
    case COMBINATION_START:
        if (m_starteda0) break;
        m_steps9c = 0;
        for (int i = 0; i < CombinationRecord::kPlayers; ++i) {
            Mob* mob = record->GetPlayer(i);
            if (mob) Part(mob)->Start(record);
        }
        for (int i = 0; i < CombinationRecord::kMembers; ++i) {
            Mob* mob = record->GetMember(i);
            if (!mob) continue;
            switch (record->m_members10[i].m_state04) {
            case CombinationRecord::Member::kCanJoin:
                Part(mob)->EndOffer(record, 1);
                break;
            case CombinationRecord::Member::kOpponent:
                Part(mob)->EndOpponent(record, 1);
                break;
            }
        }
        break;
    case COMBINATION_ANNOUNCE:
        return 1;
    case COMBINATION_BREAK:
        for (int i = 0; i < CombinationRecord::kPlayers; ++i) {
            Mob* mob = record->GetPlayer(i);
            if (mob) Part(mob)->Break(record);
        }
        for (int i = 0; i < CombinationRecord::kMembers; ++i) {
            Mob* mob = record->GetMember(i);
            if (mob) Part(mob)->BreakMember(record);
        }
        // Fighters that still hold an older record of the same combination.
        battle = GetBattle();
        for (int i = 0; i < CombinationBattle::kMobs; ++i) {
            Mob* mob = battle->GetMob(i);
            if (!mob) continue;
            CombinationRecord* held = Part(mob)->GetRecord();
            if (held->m_id00 < 0 || record->m_id00 != held->m_id00 || held->m_kind46 == COMBINATION_BREAK) continue;
            for (int k = 0; k < CombinationRecord::kPlayers; ++k) {
                Mob* player = held->GetPlayer(k);
                if (player && CombiView(player)->m_index44 == CombiView(mob)->m_index44) Part(player)->Break(record);
            }
            for (int k = 0; k < CombinationRecord::kMembers; ++k) {
                Mob* member = held->GetMember(k);
                if (member && CombiView(member)->m_index44 == CombiView(mob)->m_index44) Part(member)->BreakMember(record);
            }
        }
        break;
    }
    return 1;
}

void CombinationManager::End(const CombinationRecord* constRecord) {
    CombinationRecord* record = const_cast<CombinationRecord*>(constRecord);
    for (int i = 0; i < CombinationRecord::kPlayers; ++i) {
        Mob* mob = record->GetPlayer(i);
        if (!mob) continue;
        Part(mob)->End(record);
        if (i == 2) Part(mob)->EndOffer(record, 0);
    }
    for (int i = 0; i < CombinationRecord::kMembers; ++i) {
        Mob* mob = record->GetMember(i);
        if (!mob) continue;
        switch (record->m_members10[i].m_state04) {
        case CombinationRecord::Member::kCanJoin:
            Part(mob)->EndOffer(record, 0);
            break;
        case CombinationRecord::Member::kOpponent:
            Part(mob)->EndOpponent(record, 0);
            break;
        }
    }
    CombinationBattle* battle = GetBattle();
    for (int i = 0; i < CombinationBattle::kMobs; ++i) {
        Mob* mob = battle->GetMob(i);
        if (!mob) continue;
        CombinationRecord* held = Part(mob)->GetRecord();
        if (held->m_id00 < 0 || record->m_id00 != held->m_id00 || held->m_kind46 == COMBINATION_END) continue;
        for (int k = 0; k < CombinationRecord::kPlayers; ++k) {
            Mob* player = held->GetPlayer(k);
            if (player && CombiView(player)->m_index44 == CombiView(mob)->m_index44) Part(player)->End(record);
        }
        for (int k = 0; k < CombinationRecord::kMembers; ++k) {
            Mob* member = held->GetMember(k);
            if (!member || CombiView(member)->m_index44 != CombiView(mob)->m_index44) continue;
            switch (held->m_members10[k].m_state04) {
            case CombinationRecord::Member::kCanJoin:
                Part(member)->EndOffer(record, 0);
                break;
            case CombinationRecord::Member::kOpponent:
                Part(member)->EndOpponent(record, 0);
                break;
            }
        }
    }
}

int CombinationManager::TakeDisconnected(int owner, CombinationRecord* out, int player) {
    MonitorLock lock(m_monitor100);
    for (unsigned int i = 0; i < m_entriesa8.GetCount(); ++i) {
        if (!m_entriesa8.Entry(i).m_used98) continue;
        if (m_entriesa8.Entry(i).m_record00.m_kind46 != COMBINATION_START) continue;
        if (owner != m_entriesa8.Entry(i).m_record00.m_players04[CombinationRecord::kOwner]) continue;
        *out = m_entriesa8.Entry(i).m_record00;
        out->m_kind46 = COMBINATION_BREAK;
        unsigned int found;
        if (FindEntry(out, &found)) m_entriesa8.Entry(found).m_used98 = 0;
        return 1;
    }
    return 0;
}

inline int CombinationManager::FindStarted() {
    for (unsigned int i = 0; i < m_entriesa8.GetCount(); ++i) {
        if (m_entriesa8.Entry(i).m_used98 && m_entriesa8.Entry(i).m_record00.m_kind46 == COMBINATION_START) return i;
    }
    return -1;
}

int CombinationManager::Judge(CombinationRecord* record, int player) {
    MonitorLock lock(m_monitor100);
    CombinationBattle* battle = GetBattle();
    switch (record->m_kind46) {
    case COMBINATION_OFFER:
        if (record->m_players04[CombinationRecord::kOwner] == -1 || record->m_players04[CombinationRecord::kTarget] == -1 || !Push(record, 0)) {
            record->m_kind46 = COMBINATION_END;
        } else {
            Mob* local = battle->GetLocalMob();
            if (local) Part(local)->SetResult(0, record->m_cast44);
        }
        break;
    case COMBINATION_START: {
        // Only one combination can run.
        int started = FindStarted();
        if (started >= 0) {
            if (record->m_id00 == m_entriesa8.Entry(started).m_record00.m_id00) return 0;
            record->m_kind46 = COMBINATION_END;
            Remove(record);
            break;
        }
        unsigned int found;
        if (!FindEntry(record, &found)) {
            record->m_kind46 = COMBINATION_END;
            break;
        }
        for (unsigned int i = 0; i < m_entriesa8.GetCount(); ++i) {
            if (found == i) continue;
            if (!m_entriesa8.Entry(i).m_used98) continue;
            SendEnd(m_entriesa8.Entry(i).m_record00.m_players04[CombinationRecord::kOwner], &m_entriesa8.Entry(i).m_record00, player);
        }
        m_entriesa8.Clear();
        Push(record, 1);
        Mob* local = battle->GetLocalMobInline();
        if (local) Part(local)->SetResult(1, record->m_cast44);
        break;
    }
    case COMBINATION_END:
    case COMBINATION_ANNOUNCE:
    case COMBINATION_BREAK:
        Remove(record);
        break;
    }
    return 1;
}

void CombinationManager::Pack(const CombinationRecord* record, CombinationPacketBody* out) {
    out->Initialize();
    out->m_id00 = record->m_id00;
    out->m_owner04 = static_cast<signed char>(record->m_players04[CombinationRecord::kOwner]);
    out->m_target05 = static_cast<signed char>(record->m_players04[CombinationRecord::kTarget]);
    out->m_partner06 = static_cast<signed char>(record->m_players04[CombinationRecord::kPartner]);
    for (int i = 0; i < CombinationRecord::kMembers; ++i) {
        out->m_indices07[i] = static_cast<signed char>(record->m_members10[i].m_index00);
        out->m_states0c[i] = static_cast<signed char>(record->m_members10[i].m_state04);
    }
    out->m_attacker11 = static_cast<signed char>(record->m_attacker38);
    out->m_slot12 = static_cast<signed char>(record->m_slot3a);
    out->m_actionBase14 = static_cast<short>(record->m_actionBase3c);
    out->m_skill16 = static_cast<short>(record->m_skill40);
    out->m_cast18 = record->m_cast44;
    out->m_kind1c = record->m_kind46;
    out->m_noHit1d = record->m_noHit47;
    out->m_marker1e = record->m_marker48;
    out->m_code20 = record->m_code4a;
    out->m_value22 = record->m_value4c;
    out->m_value24 = record->m_value50;
    out->m_value28 = record->m_value54;
    out->m_value2c = record->m_value58;
    out->m_value30 = record->m_value5c;
    out->m_value34 = record->m_value60;
    out->m_direction38[0] = record->m_direction64[0];
    out->m_direction38[1] = record->m_direction64[1];
    out->m_direction38[2] = record->m_direction64[2];
    out->m_frames44 = record->m_frames70;
    out->m_flags48 = record->m_flags74;
    out->m_guard4c = record->m_guard78;
    out->m_guard4d = record->m_guard79;
    out->m_breaks4e = record->m_breaks7a;
    out->m_remoteFrames50 = record->m_remoteFrames7c;
    out->m_value54 = record->m_value80;
    out->m_value58 = record->m_value84;
    out->m_damageRate5c = record->m_damageRate88;
    out->m_partnerRate60 = record->m_partnerRate8c;
    out->m_charaRate64 = record->m_charaRate90;
    out->m_time68 = record->m_time94;
}

void CombinationManager::Unpack(const CombinationPacketBody* body, CombinationRecord* out) {
    out->Initialize();
    out->m_id00 = body->m_id00;
    if (body->m_owner04 >= 0) out->m_players04[CombinationRecord::kOwner] = body->m_owner04;
    if (body->m_target05 >= 0) out->m_players04[CombinationRecord::kTarget] = body->m_target05;
    if (body->m_partner06 >= 0) out->m_players04[CombinationRecord::kPartner] = body->m_partner06;
    for (int i = 0; i < CombinationRecord::kMembers; ++i) {
        if (body->m_indices07[i] >= 0) {
            out->m_members10[i].m_index00 = body->m_indices07[i];
            out->m_members10[i].m_state04 = body->m_states0c[i];
        }
    }
    out->m_attacker38 = body->m_attacker11;
    out->m_slot3a = body->m_slot12;
    out->m_actionBase3c = body->m_actionBase14;
    out->m_skill40 = body->m_skill16;
    out->m_cast44 = body->m_cast18;
    out->m_kind46 = body->m_kind1c;
    out->m_noHit47 = body->m_noHit1d;
    out->m_marker48 = body->m_marker1e;
    out->m_code4a = body->m_code20;
    out->m_value4c = body->m_value22;
    out->m_value50 = body->m_value24;
    out->m_value54 = body->m_value28;
    out->m_value58 = body->m_value2c;
    out->m_value5c = body->m_value30;
    out->m_value60 = body->m_value34;
    out->m_direction64[0] = body->m_direction38[0];
    out->m_direction64[1] = body->m_direction38[1];
    out->m_direction64[2] = body->m_direction38[2];
    out->m_frames70 = body->m_frames44;
    out->m_flags74 = body->m_flags48;
    out->m_guard78 = body->m_guard4c;
    out->m_guard79 = body->m_guard4d;
    out->m_breaks7a = body->m_breaks4e;
    out->m_remoteFrames7c = body->m_remoteFrames50;
    out->m_value80 = body->m_value54;
    out->m_value84 = body->m_value58;
    out->m_damageRate88 = body->m_damageRate5c;
    out->m_partnerRate8c = body->m_partnerRate60;
    out->m_charaRate90 = body->m_charaRate64;
    out->m_time94 = body->m_time68;
}

Mob* CombinationBattle::GetLocalMob() { return GetMob(m_local7c.GetIndex()); }

int CombinationManager::HasStep(int step) { return (m_steps9c & step) != 0; }

int CombinationManager::IsWaiting(Mob* mob) {
    if (!mob || CombiView(mob)->m_state15c0 != 0x47) return 0;
    Mob* owner = Part(mob)->GetOwner();
    if (!owner || CombiView(owner)->m_state15c0 != 0x46) return 0;
    Mob* target = Part(owner)->GetTarget();
    if (!target || CombiView(target)->m_index44 != CombiView(mob)->m_index44) return 0;
    return 1;
}

int CombinationManager::CanJoin(Mob* mob, Mob* attacker) {
    if (!mob || !attacker) return 0;
    CombinationRecord* record = Part(mob)->GetRecord();
    for (int i = 0; i < CombinationRecord::kMembers; ++i) {
        Mob* member = record->GetMember(i);
        if (member && record->m_members10[i].m_state04 == CombinationRecord::Member::kCanJoin &&
            CombiView(attacker)->m_index44 == CombiView(member)->m_index44) {
            return 1;
        }
    }
    return 0;
}

int CombinationManager::FindEntry(const CombinationRecord* record, unsigned int* out) {
    *out = 0;
    for (unsigned int i = 0; i < m_entriesa8.GetCount(); ++i) {
        if (m_entriesa8.Entry(i).m_used98 && m_entriesa8.Entry(i).m_record00.m_id00 == record->m_id00) {
            *out = i;
            return 1;
        }
    }
    return 0;
}

void CombinationManager::Remove(const CombinationRecord* record) {
    unsigned int found;
    if (FindEntry(record, &found)) m_entriesa8.Entry(found).m_used98 = 0;
}

void CombinationManager::Queue(const CombinationRecord* record) { m_queue08.Push(*record); }

void CombinationMarkerList::Grow(unsigned int capacity) {
    CombinationMarker* data = XG_NEW CombinationMarker[capacity];
    m_capacity08 = capacity;
    m_count0c = m_count0c >= capacity ? capacity : m_count0c;
    memcpy(data, m_data00, m_count0c * sizeof(CombinationMarker));
    delete[] m_data00;
    m_data00 = data;
}

void CombinationManager::Reset() {
    CombinationBattle* battle = GetBattle();
    Clear();
    for (int i = 0; i < CombinationBattle::kMobs; ++i) {
        Mob* mob = battle->GetMob(i);
        if (mob) Part(mob)->Reset();
    }
}

void CombinationManager::ReleaseCamera(Mob* mob) {
    if (!mob || !mob->IsLocalPlayer()) return;
    m_focus98 = -1;
    if (g_14157f168) reinterpret_cast<CameraManager*>(g_14157f168)->EndVersus();
}

void CombinationManager::Forget(Mob* mob) {
    if (!mob) return;
    for (unsigned int i = 0; i < m_queue08.GetCount(); ++i) {
        CombinationRecord& record = m_queue08.At(i);
        if (record.m_players04[CombinationRecord::kOwner] == CombiView(mob)->m_index44) record.m_players04[CombinationRecord::kOwner] = -1;
        if (record.m_players04[CombinationRecord::kTarget] == CombiView(mob)->m_index44) record.m_players04[CombinationRecord::kTarget] = -1;
        if (record.m_players04[CombinationRecord::kPartner] == CombiView(mob)->m_index44) record.m_players04[CombinationRecord::kPartner] = -1;
        for (int k = 0; k < CombinationRecord::kMembers; ++k) {
            if (record.m_members10[k].m_index00 == CombiView(mob)->m_index44) {
                record.m_members10[k].m_index00 = -1;
                record.m_members10[k].m_state04 = -1;
            }
        }
    }
}

void CombinationManager::Clear() {
    m_queue08.Clear();
    if (m_queue08.GetCapacity() != 8) m_queue08.Grow(8);
    m_arrivals50.Clear();
    if (m_arrivals50.GetCapacity() != 8) m_arrivals50.Grow(8);
    m_steps9c = 0;
    m_focus98 = -1;
}

static inline int IsNearer(float distance, float best) { return best > distance; }

// The untried marker of a range that is the most ahead; among those without an
// angle the nearest or the farthest.
__forceinline int CombinationMarkerList::Find(int range, int nearest) const {
    int found = -1;
    float angle = 3.402823466e+38f;
    float distance = nearest ? 3.402823466e+38f : -1.0f;
    for (int i = 0; i < static_cast<int>(m_count0c); ++i) {
        const CombinationMarker& marker = m_data00[i];
        if (marker.m_tried00) continue;
        if (marker.m_range04 != range && range != -1) continue;
        if (marker.m_angle44 < angle) {
            angle = marker.m_angle44;
            distance = marker.m_distance40;
            found = i;
        } else if (angle == 3.402823466e+38f) {
            if (nearest ? IsNearer(marker.m_distance40, distance) : marker.m_distance40 > distance) {
                distance = marker.m_distance40;
                found = i;
            }
        }
    }
    return found;
}
__forceinline int CombinationMarkerList::FindNearest() const {
    int found = -1;
    float angle = 3.402823466e+38f;
    float distance = 3.402823466e+38f;
    for (int i = 0; i < static_cast<int>(m_count0c); ++i) {
        const CombinationMarker& marker = m_data00[i];
        if (marker.m_angle44 < angle) {
            angle = marker.m_angle44;
            distance = marker.m_distance40;
            found = i;
        } else if (angle == 3.402823466e+38f && marker.m_distance40 < distance) {
            distance = marker.m_distance40;
            found = i;
        }
    }
    return found;
}

int CombinationManager::FindMarker(Mob* mob, int ahead) {
    int result = -1;
    if (!mob) return -1;
    CombinationStage* stage = GetBattle()->m_stage3970;
    if (!stage) return -1;
    m_markersf0.Clear();
    Eva::EmVector center = mob->GetCenterPos();
    const int count = stage->GetPointCount();
    for (int i = 0; i < count; ++i) {
        CombinationStagePoint* point = stage->GetPoint(i);
        if (!point) continue;
        const char* name = point->m_name28.c_str();
        if (!name) continue;
        std::string pattern("CMB_PNT_");
        pattern += ".*";
        std::regex expression(pattern, std::regex::icase);
        std::smatch match;
        std::string text(name);
        if (!std::regex_match(text, match, expression)) continue;
        CombinationMarker marker;
        if (sub_140279a10(point->m_name28.c_str(), stage, &marker.m_position20, &marker.m_direction30)) {
        marker.m_index08 = i;
        marker.m_offset10.v = _mm_sub_ps(center.v, marker.m_position20.v);
        marker.m_distance40 = marker.m_offset10.y * marker.m_offset10.y + marker.m_offset10.x * marker.m_offset10.x +
                              marker.m_offset10.z * marker.m_offset10.z;
        if (ahead && CombiView(mob)->m_targeta20) {
            Eva::EmVector way;
            way.v = _mm_sub_ps(marker.m_position20.v, center.v);
            const float length = sqrtf(way.y * way.y + way.x * way.x + way.z * way.z);
            if (length != 0.0f) way.v = _mm_mul_ps(way.v, _mm_set_ps1(1.0f / length));
            const Eva::EmVector& look = mob->GetDir();
            marker.m_angle44 = acosf(way.y * look.y + way.x * look.x + way.z * look.z) * 57.2957764f;
        }
        if (marker.m_distance40 <= 400.0f) {
            marker.m_range04 = 0;
        } else {
            marker.m_range04 = marker.m_distance40 <= 1600.0f ? 1 : 2;
        }
        m_markersf0.Add(marker);
        }
    }
    const int passes[3][2] = {{1, 1}, {0, 0}, {2, 1}};  // range, whether the nearest is wanted
    for (int pass = 0; pass < 3; ++pass) {
        for (;;) {
            const int found = m_markersf0.Find(passes[pass][0], passes[pass][1]);
            if (found == -1) break;
            CombinationMarker& marker = m_markersf0.m_data00[static_cast<unsigned int>(found)];
            marker.m_tried00 = 1;
            Eva::EmVector from = center;
            Eva::EmVector to = marker.m_position20;
            Eva::EmVector stop = Eva::EmMathConst::vW;
            Eva::EmVector out = Eva::EmMathConst::vW;
            CombinationRayHit hit;
            to.y += 0.1f;
            if (sub_1401441f0(&from, &to, 0x1f, &stop, &out, &hit)) continue;
            result = m_markersf0.m_data00[static_cast<unsigned int>(found)].m_index08;
            break;
        }
        if (result != -1) return result;
    }
    const int found = m_markersf0.FindNearest();
    if (found != -1) result = m_markersf0.m_data00[static_cast<unsigned int>(found)].m_index08;
    return result;
}

void CombinationManager::Send(int index, const CombinationRecord* record, int player) {
    CombinationBattle* battle = GetBattle();
    if (battle->m_local7c.IsHost()) {
        CombinationRecord answer = *record;
        Judge(&answer, player);
        m_queue08.Push(answer);
        return;
    }
    Mob* mob = battle->GetMob(index);
    if (!mob) return;
    switch (record->m_kind46) {
    case COMBINATION_OFFER:
        Request(record, CombiView(mob)->m_index44, player);
        break;
    case COMBINATION_END:
        Request(record, CombiView(mob)->m_index44, player);
        break;
    case COMBINATION_START:
        Request(record, CombiView(mob)->m_index44, player);
        break;
    case COMBINATION_ANNOUNCE:
        Request(record, CombiView(mob)->m_index44, player);
        break;
    case COMBINATION_BREAK:
        Request(record, CombiView(mob)->m_index44, player);
        break;
    }
}

void CombinationManager::SendEnd(int index, const CombinationRecord* record, int player) {
    if (record->m_id00 < 0) return;
    CombinationRecord copy = *record;
    copy.m_kind46 = COMBINATION_END;
    copy.m_noHit47 = 0;
    Send(index, &copy, player);
}

void CombinationManager::Announce(int index, const CombinationRecord* record, int player) {
    if (record->m_id00 < 0) return;
    CombinationRecord copy = *record;
    copy.m_kind46 = COMBINATION_ANNOUNCE;
    copy.m_noHit47 = 0;
    Send(index, &copy, player);
}

void CombinationManager::SendDisconnect(int value, int player) {
    CombinationDisconnectData data;
    ++m_sequence04;
    data.m_player02 = static_cast<signed char>(player);
    data.m_sequence04 = m_sequence04;
    data.m_value08 = static_cast<short>(value);
    CPacketSystemCombiNetDisconnectReq packet(&data);
    g_14157f0b0->Send(&packet, 2, 1);
}

void CombinationManager::Request(const CombinationRecord* record, int index, int player) {
    CombinationBattle* battle = GetBattle();
    CombinationRequestData data;
    ++m_sequence04;
    data.m_index02 = static_cast<signed char>(index);
    data.m_sequence04 = m_sequence04;
    Pack(record, &data.m_body08);
    if (static_cast<unsigned int>(index) <= 13) {
        data.m_cast74 = static_cast<short>(battle->GetMob(index)->GetQuestCastValue());
    }
    data.m_player76 = static_cast<short>(player);
    CPacketSystemCombinationReq packet(&data);
    g_14157f0b0->Send(&packet, 2, 1);
}

void CombinationManager::ReportWall(int index, const CombinationRecord* record, int player, int hit) {
    if (record->m_id00 < 0) return;
    CombinationRecord copy = *record;
    copy.m_kind46 = COMBINATION_BREAK;
    copy.m_noHit47 = hit == 0;
    Send(index, &copy, player);
}

void CombinationManager::SetCamera(Mob* mob, int focus, int owner, int partner, int target) {
    if (!mob || !mob->IsLocalPlayer()) return;
    m_focus98 = focus;
    if (g_14157f168) reinterpret_cast<CameraManager*>(g_14157f168)->StartVersus(owner, partner, target);
}

int CombinationManager::CreateStart(CombinationRecord* out, CombinationRecord* running, Mob* mob, Mob* attacker,
                                    const MobHitEntry* hit) {
    if (!mob || !attacker || !hit) return 0;
    out->m_id00 = running->m_id00;
    out->m_attacker38 = running->m_attacker38;
    out->m_slot3a = running->m_slot3a;
    out->m_actionBase3c = running->m_actionBase3c;
    out->m_skill40 = running->m_skill40;
    out->m_cast44 = running->m_cast44;
    out->m_charaRate90 = running->m_charaRate90;
    out->m_kind46 = COMBINATION_START;
    out->m_noHit47 = 0;
    Mob* owner = running->GetPlayer(0);
    if (!SetHit(out, owner, mob, attacker, hit, 0)) return 0;
    int count = 0;
    for (int i = 0; i < CombinationRecord::kMembers; ++i) {
        if (!running->GetMember(i)) continue;
        if (running->m_members10[i].m_index00 == CombiView(attacker)->m_index44) continue;
        out->m_members10[count].m_index00 = running->m_members10[i].m_index00;
        out->m_members10[count].m_state04 = running->m_members10[i].m_state04;
        ++count;
    }
    out->m_damageRate88 = 1.0f;
    out->m_partnerRate8c = 1.0f;
    if (out->m_slot3a != -1) {
        const MobStatsB0::SkillData* skill = CombiView(owner)->m_statsb0.GetSkills()[out->m_slot3a].m_data00;
        if (skill) {
            // The less health the two have left, the stronger.
            struct Point {
                float m_health;
                float m_rate;
            };
            const Point points[3] = {{0.0f, 1.3f}, {0.5f, 1.0f}, {1.0f, 0.6f}};
            const float ratio =
                (CombiView(attacker)->m_statsb0.m_value50 + CombiView(owner)->m_statsb0.m_value50) / (CombiView(attacker)->m_statsb0.m_factor054 + CombiView(owner)->m_statsb0.m_factor054);
            float health = 0.0f;
            if (ratio >= 0.0f) health = ratio < 1.0f ? ratio : 1.0f;
            int low = 0;
            int high = 1;
            for (int i = 0; i < 2; ++i) {
                if (health >= points[i].m_health && health <= points[i + 1].m_health) {
                    low = i;
                    high = i + 1;
                    break;
                }
            }
            const float rate = points[low].m_rate + (health - points[low].m_health) /
                                                        (points[low].m_health - points[high].m_health) *
                                                        (points[low].m_rate - points[high].m_rate);
            float ownerDamage;
            float partnerDamage;
            float targetDamage;
            switch (static_cast<short>(skill->m_kind36)) {
            case 1:
            case 6:
                ownerDamage = CombiView(owner)->m_statsb0.Func18350(CombiView(owner)->m_index44);
                partnerDamage = CombiView(attacker)->m_statsb0.Func18350(CombiView(attacker)->m_index44);
                targetDamage = CombiView(mob)->m_statsb0.Func118220(CombiView(mob)->m_index44, -1, 0);
                break;
            default:
                ownerDamage = CombiView(owner)->m_statsb0.Func181B0(CombiView(owner)->m_index44);
                partnerDamage = CombiView(attacker)->m_statsb0.Func181B0(CombiView(attacker)->m_index44);
                targetDamage = CombiView(mob)->m_statsb0.Func118080(CombiView(mob)->m_index44, -1, 0);
                break;
            }
            float avatars = 1.0f;
            if (CombiView(owner)->m_statsb0.m_flags00 & 1) avatars = 0.95f;
            if (CombiView(attacker)->m_statsb0.m_flags00 & 1) avatars -= 0.05f;
            out->m_damageRate88 = (partnerDamage + ownerDamage) * out->m_charaRate90 * 0.5f * rate * avatars;
            out->m_partnerRate8c = targetDamage;
        }
    }
    out->m_marker48 = static_cast<short>(FindMarker(mob, 0));
    return 1;
}

// The parts of a hit table entry a combination copies.
struct CombinationHit {
    unsigned short m_code00;
    unsigned char unk02[0x28 - 0x02];
    float m_value28;
    unsigned char unk2c[0x32 - 0x2c];
    short m_remoteTime32;
    unsigned char unk34[0x3a - 0x34];
    short m_value3a;
    float m_value3c;
    float m_value40;
    float m_value44;
    float m_value48;
    unsigned char unk4c[2];
    unsigned short m_time4e;
    unsigned char unk50[0x64 - 0x50];
    unsigned int m_flags64;
    unsigned char unk68[0x76 - 0x68];
    unsigned short m_value76;
    unsigned char unk78[4];
    float m_value7c;
};

int CombinationManager::SetHit(CombinationRecord* out, Mob* owner, Mob* target, Mob* partner, const MobHitEntry* entry,
                               int breaks) {
    const CombinationHit* hit = reinterpret_cast<const CombinationHit*>(entry);
    if (!owner || !target || !hit) return 0;
    out->m_players04[CombinationRecord::kOwner] = CombiView(owner)->m_index44;
    out->m_players04[CombinationRecord::kTarget] = CombiView(target)->m_index44;
    out->m_players04[CombinationRecord::kPartner] = partner ? CombiView(partner)->m_index44 : -1;
    out->m_code4a = hit->m_code00;
    out->m_value4c = hit->m_value3a;
    out->m_value50 = hit->m_value28;
    out->m_value54 = hit->m_value3c;
    out->m_value58 = hit->m_value40;
    out->m_value5c = hit->m_value44;
    out->m_value60 = hit->m_value48;
    out->m_direction64[0] = CombiView(target)->m_hitDir1d70.x;
    out->m_direction64[1] = CombiView(target)->m_hitDir1d70.y;
    out->m_direction64[2] = CombiView(target)->m_hitDir1d70.z;
    out->m_frames70 = hit->m_time4e;
    out->m_flags74 = hit->m_flags64;
    out->m_guard78 = CombiView(target)->m_links1e20[0] ? static_cast<signed char>(CombiView(CombiView(target)->m_links1e20[0])->m_index44) : -1;
    out->m_guard79 = CombiView(target)->m_links1e20[1] ? static_cast<signed char>(CombiView(CombiView(target)->m_links1e20[1])->m_index44) : -1;
    out->m_breaks7a = static_cast<unsigned char>(breaks);
    out->m_remoteFrames7c = hit->m_remoteTime32;
    out->m_value80 = hit->m_value76;
    out->m_value84 = hit->m_value7c;
    out->m_damageRate88 = 1.0f;
    out->m_partnerRate8c = 1.0f;
    out->m_time94 = 55.0f;
    return 1;
}

static inline int GetActionBase(int slot) { return slot == -1 ? 0 : g_14157f99c[slot]; }

static inline int CanBePartner(CombinationBattle* battle, const CombinationSetFile* sets, const CombinationSkillEntry* skill,
                               Mob* attacker, int slot, Mob* other) {
    if (CombiView(other)->m_statsb0.m_flags00 & 1) return 1;
    if (Part(other)->HasPartnerSkill() && Part(attacker)->KnowsPartner(slot, other)) return 1;
    for (int k = 0; k < 8; ++k) {
        const int partner = skill->m_partnersa0[k];
        if (partner < 0 || partner != CombiView(other)->m_statsb0.m_model0c) continue;
        const CombinationSetEntry* set =
            sets->Find(static_cast<unsigned short>(CombiView(other)->m_statsb0.m_character04),
                       static_cast<unsigned short>(CombiView(other)->m_statsb0.m_partSet08),
                       battle->m_choices0000[static_cast<unsigned int>(CombiView(other)->m_index44)].m_preset1d4);
        if (!set) continue;
        for (int n = 0; n < 3; ++n) {
            if (set->m_skills06[n] >= 0 && set->m_skills06[n] == skill->m_id08) return 1;
        }
    }
    return 0;
}

int CombinationManager::CreateOffer(CombinationRecord* out, Mob* mob, Mob* attacker, const BcmEntry* command, int slot,
                                    const MobHitEntry* hit, int breaks) {
    if (!mob || !attacker || !command || !hit) return 0;
    CombinationBattle* battle = GetBattle();
    int any = 0;
    out->m_kind46 = COMBINATION_OFFER;
    out->m_noHit47 = 0;
    if (!SetHit(out, attacker, mob, nullptr, hit, breaks)) return 0;
    const int skillId = Part(attacker)->GetSkillId(slot);
    if (skillId < 0) return 0;
    const CombinationSkillFile* skills = static_cast<const CombinationSkillFile*>(g_141568238->GetData(2));
    if (!skills) return 0;
    const CombinationSetFile* sets = static_cast<const CombinationSetFile*>(g_141568238->GetData(3));
    if (!sets) return 0;
    if (!skills->Find(static_cast<short>(skillId))) return 0;
    const CombinationSkillEntry* skill = skills->Find(static_cast<short>(skillId));
    if (!skill) return 0;
    if (battle->IsQuestMode()) {
        void* object = sub_1408147f0(attacker);
        if (object) {
            typedef int(__fastcall * Function)(void*);
            const int value = reinterpret_cast<Function>((*reinterpret_cast<void***>(object))[0x2b8 / 8])(object);
            if (value == sub_140815700()) return 0;
        }
    }
    if (MobGetFormKind(attacker) == 12) return 0;
    if (MobGetFormKind(attacker) == 11) return 0;
    if (MobGetFormKind(attacker) == 14) return 0;
    out->m_attacker38 = static_cast<short>(CombiView(attacker)->m_index44);
    out->m_slot3a = static_cast<short>(slot);
    out->m_actionBase3c = GetActionBase(slot);
    out->m_skill40 = skillId;
    out->m_cast44 = static_cast<short>(attacker->GetQuestCastValue());
    out->m_charaRate90 = 1.0f;
    // An avatar counts as the character that teaches the skill.
    const int chara = (CombiView(attacker)->m_statsb0.m_flags00 & 1) ? skill->m_charab0 : CombiView(attacker)->m_statsb0.m_character04;
    const int index = GetCharaIndex(chara);
    if (index != -1) {
        static const float rates[5] = {1.0f, 1.1f, 1.2f, 1.3f, 1.5f};
        if ((index >= 0x2e && index <= 0x3d) || (index >= 0x40 && index <= 0x44)) {
            out->m_charaRate90 = 1.5f;
        } else {
            const int rank = GetCharaRank(index);
            if (rank >= 0) {
                if (rank < 5) {
                    out->m_charaRate90 = rates[rank];
                } else {
                    out->m_charaRate90 = 1.5f;
                }
            }
        }
    }
    for (int i = 0; i < CombinationRecord::kMembers; ++i) {
        out->m_members10[i].Clear();
    }
    int count = 0;
    for (int i = 0; i < CombinationBattle::kMobs; ++i) {
        Mob* other = battle->GetMob(i);
        if (!other) continue;
        if (CombiView(other)->m_index44 == CombiView(attacker)->m_index44 || CombiView(other)->m_index44 == CombiView(mob)->m_index44) continue;
        if (!battle->CanTakePart(CombiView(attacker)->m_index44, CombiView(other)->m_index44)) continue;
        if (battle->IsQuestMode()) {
            typedef int(__fastcall * Function)(CombinationQuest*, int);
            CombinationQuestSystem* system = g_1415681b8;
            if (system->m_questa08 &&
                reinterpret_cast<Function>((*reinterpret_cast<void***>(system->m_questa08))[0xa8 / 8])(system->m_questa08, i)) continue;
            if (system->m_questa08 &&
                reinterpret_cast<Function>((*reinterpret_cast<void***>(system->m_questa08))[0xa0 / 8])(system->m_questa08, i)) continue;
        }
        if (MobStateUtil::IsInCombiStart(other) || MobStateUtil::IsInCombiSkill(other)) continue;
        if (CallMob(other, 0x1f0 / 8) || CallMob(other, 0x208 / 8)) continue;
        out->m_members10[count].m_index00 = CombiView(other)->m_index44;
        int state = CombinationRecord::Member::kOpponent;
        if (battle->AreAllies(CombiView(attacker)->m_index44, CombiView(other)->m_index44)) {
            if (MobGetFormKind(other) == 12) continue;
            if (MobGetFormKind(other) == 11) continue;
            if (MobGetFormKind(other) == 14) continue;
            if (CanBePartner(battle, sets, skill, attacker, slot, other)) {
                any = 1;
                state = CombinationRecord::Member::kCanJoin;
            } else {
                state = CombinationRecord::Member::kCannotJoin;
            }
        }
        out->m_members10[count].m_state04 = state;
        ++count;
    }
    return any ? 1 : 0;
}

void CombinationManager::ReportArrival(const CombinationRecord* record) { m_arrivals50.Push(*record); }

void CombinationManager::SetStarted() { m_starteda0 = 1; }

}}}
