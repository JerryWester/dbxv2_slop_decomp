#include "Game/Quest/Cate/QuestHighLevelCategory.h"
#include "Game/System/UserLog.h"
#include "XG/Heap.h"
#include <algorithm>

extern template void std::vector<int>::_Tidy();  // 0x1400577f0

namespace XG {
namespace Game {
namespace Quest {

// GUESS: names. The status block of a cast (at +0x40) and its stat-rate setters.
struct HighLevelStatus {
    int GetLevel();                        // sub_1407e61d0
    void SetDamageRate(float rate);        // sub_1407e6450
    void SetKiDamageRate(float rate);      // sub_1407e64e0
    void SetStrikeDamageRate(float rate);  // sub_1407e6500
    void SetSuperDamageRate(float rate);   // sub_1407e6520
    void SetDefenseRate(float rate);       // sub_1401c43a0
    void SetKiDefenseRate(float rate);     // sub_1407e64d0
    void SetStrikeDefenseRate(float rate);  // sub_1407e64f0
    void SetSuperDefenseRate(float rate);   // sub_1407e6510
};

#define XG_HL_SLOT(n) virtual void vf##n() = 0;
struct HighLevelPlayer {
    XG_HL_SLOT(00) XG_HL_SLOT(01) XG_HL_SLOT(02) XG_HL_SLOT(03) XG_HL_SLOT(04) XG_HL_SLOT(05)
    XG_HL_SLOT(06) XG_HL_SLOT(07) XG_HL_SLOT(08) XG_HL_SLOT(09) XG_HL_SLOT(10) XG_HL_SLOT(11)
    XG_HL_SLOT(12) XG_HL_SLOT(13) XG_HL_SLOT(14) XG_HL_SLOT(15) XG_HL_SLOT(16) XG_HL_SLOT(17)
    XG_HL_SLOT(18) XG_HL_SLOT(19) XG_HL_SLOT(20) XG_HL_SLOT(21) XG_HL_SLOT(22) XG_HL_SLOT(23)
    XG_HL_SLOT(24) XG_HL_SLOT(25) XG_HL_SLOT(26) XG_HL_SLOT(27) XG_HL_SLOT(28) XG_HL_SLOT(29)
    XG_HL_SLOT(30) XG_HL_SLOT(31) XG_HL_SLOT(32) XG_HL_SLOT(33) XG_HL_SLOT(34) XG_HL_SLOT(35)
    XG_HL_SLOT(36) XG_HL_SLOT(37) XG_HL_SLOT(38)
    virtual void Refresh(int flags) = 0;  // [39]
    XG_HL_SLOT(40) XG_HL_SLOT(41) XG_HL_SLOT(42) XG_HL_SLOT(43) XG_HL_SLOT(44) XG_HL_SLOT(45)
    XG_HL_SLOT(46) XG_HL_SLOT(47) XG_HL_SLOT(48) XG_HL_SLOT(49) XG_HL_SLOT(50) XG_HL_SLOT(51)
    XG_HL_SLOT(52) XG_HL_SLOT(53) XG_HL_SLOT(54) XG_HL_SLOT(55) XG_HL_SLOT(56) XG_HL_SLOT(57)
    XG_HL_SLOT(58) XG_HL_SLOT(59) XG_HL_SLOT(60) XG_HL_SLOT(61) XG_HL_SLOT(62) XG_HL_SLOT(63)
    XG_HL_SLOT(64) XG_HL_SLOT(65) XG_HL_SLOT(66) XG_HL_SLOT(67) XG_HL_SLOT(68) XG_HL_SLOT(69)
    XG_HL_SLOT(70) XG_HL_SLOT(71) XG_HL_SLOT(72) XG_HL_SLOT(73) XG_HL_SLOT(74)
    virtual int IsAlive() = 0;  // [75]
    XG_HL_SLOT(76) XG_HL_SLOT(77) XG_HL_SLOT(78) XG_HL_SLOT(79) XG_HL_SLOT(80) XG_HL_SLOT(81)
    XG_HL_SLOT(82) XG_HL_SLOT(83) XG_HL_SLOT(84)
    virtual int GetId() = 0;    // [85]
    XG_HL_SLOT(86)
    virtual int GetTeam() = 0;  // [87]

    unsigned char m_unknown008[0x40 - 8];
    HighLevelStatus m_status40;  // +0x40
};
#undef XG_HL_SLOT

struct QuestCast {
    int GetIndex();  // sub_1407de420

    unsigned char m_unknown000[0x304];
    unsigned int m_flags304;
};

struct HighLevelCast : HighLevelPlayer {
    unsigned char m_unknown048[0x2f8 - 0x48];
    unsigned char m_flags2f8;
    unsigned char m_unknown2f9[0x358 - 0x2f9];
    int m_excluded358;
};

struct HighLevelMap {
    int GetPlayerCount();                    // sub_1407e2eb0
    HighLevelPlayer* GetPlayer(int index);   // sub_1407e2e30
    HighLevelCast* GetCast(int index);       // sub_1407e3530
    unsigned int GetCastCount();             // sub_1407e35b0
};

struct HighLevelFlags {
    void Add(int flag);          // sub_14081a630
    void Set(int flag, int on);  // sub_14081a8d0
};

struct HighLevelQuestSystem {
    int GetCategory() const { return m_category0a0 >= 0x13 ? 0x12 : m_category0a0; }

    unsigned char m_unknown000[0xa0];
    int m_category0a0;
    unsigned char m_unknown0a4[0x950 - 0xa4];
    HighLevelFlags* m_flags950;
    unsigned char m_unknown958[0x960 - 0x958];
    HighLevelMap* m_map960;
};
extern HighLevelQuestSystem* g_1415681b8;

int IsBossHitByShotChanged(int set);  // 0x140817d00

// GUESS: names. The battle's member slots, raid bosses and the boss camera.
struct HighLevelSlots {
    int GetLocalIndex();  // nt_training_qol_140092050
};
struct HighLevelCamera {
    void Focus(int mode, int target, float duration);  // sub_14010f670
};
struct HighLevelMember {
    unsigned char m_unknown0000[0x1fd0];
    HighLevelCamera m_camera1fd0;
    unsigned char m_unknown1fd1[0x2020 - 0x1fd1];
    void* m_target2020;
    unsigned char m_unknown2028[0x2134 - 0x2028];
    unsigned int m_state2134;
};
int GetMemberState(HighLevelMember* member);  // sub_1400c9340

// The shot of a fighter that the battle keeps (Shot::IActor).
struct HighLevelShot {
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
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual int IsActive() = 0;  // [14]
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
    virtual void vf27() = 0;
    virtual float GetHp() = 0;  // [28]
};

struct HighLevelBattle {
    unsigned char m_unknown0000[0x7c];
    HighLevelSlots m_slots7c;
    unsigned char m_unknown007d[0x3a58 - 0x7d];
    HighLevelMember* m_members3a58[14];
    unsigned char m_unknown3ac8[0x6f20 - 0x3ac8];
    int m_team6f20;
    unsigned char m_unknown6f24[0xd140 - 0x6f24];
    HighLevelShot* m_shots0d140[8];
};
extern HighLevelBattle* g_1415681c0;

struct HighLevelChara {
    int IsOrdOrCkdSkill();  // sub_1400cfab0

    unsigned char m_unknown0000[0x44];
    int m_target44;
    unsigned char m_unknown0048[0x1288 - 0x48];
    int m_skill1288;
    unsigned char m_unknown128c[0x15c0 - 0x128c];
    int m_kind15c0;
};

#define XG_HL_SLOT(n) virtual void vf##n() = 0;
struct HighLevelEventCast {
    XG_HL_SLOT(00) XG_HL_SLOT(01) XG_HL_SLOT(02) XG_HL_SLOT(03) XG_HL_SLOT(04) XG_HL_SLOT(05)
    XG_HL_SLOT(06) XG_HL_SLOT(07) XG_HL_SLOT(08) XG_HL_SLOT(09) XG_HL_SLOT(10) XG_HL_SLOT(11)
    XG_HL_SLOT(12) XG_HL_SLOT(13) XG_HL_SLOT(14) XG_HL_SLOT(15) XG_HL_SLOT(16) XG_HL_SLOT(17)
    XG_HL_SLOT(18) XG_HL_SLOT(19) XG_HL_SLOT(20) XG_HL_SLOT(21) XG_HL_SLOT(22) XG_HL_SLOT(23)
    XG_HL_SLOT(24) XG_HL_SLOT(25) XG_HL_SLOT(26) XG_HL_SLOT(27) XG_HL_SLOT(28) XG_HL_SLOT(29)
    XG_HL_SLOT(30) XG_HL_SLOT(31) XG_HL_SLOT(32) XG_HL_SLOT(33) XG_HL_SLOT(34) XG_HL_SLOT(35)
    XG_HL_SLOT(36)
    virtual HighLevelChara* GetChara() = 0;  // [37]
    XG_HL_SLOT(38) XG_HL_SLOT(39) XG_HL_SLOT(40) XG_HL_SLOT(41) XG_HL_SLOT(42) XG_HL_SLOT(43)
    XG_HL_SLOT(44) XG_HL_SLOT(45) XG_HL_SLOT(46) XG_HL_SLOT(47) XG_HL_SLOT(48) XG_HL_SLOT(49)
    XG_HL_SLOT(50) XG_HL_SLOT(51) XG_HL_SLOT(52) XG_HL_SLOT(53) XG_HL_SLOT(54) XG_HL_SLOT(55)
    XG_HL_SLOT(56) XG_HL_SLOT(57) XG_HL_SLOT(58) XG_HL_SLOT(59) XG_HL_SLOT(60) XG_HL_SLOT(61)
    XG_HL_SLOT(62) XG_HL_SLOT(63) XG_HL_SLOT(64) XG_HL_SLOT(65) XG_HL_SLOT(66) XG_HL_SLOT(67)
    XG_HL_SLOT(68) XG_HL_SLOT(69) XG_HL_SLOT(70) XG_HL_SLOT(71) XG_HL_SLOT(72) XG_HL_SLOT(73)
    XG_HL_SLOT(74) XG_HL_SLOT(75) XG_HL_SLOT(76) XG_HL_SLOT(77) XG_HL_SLOT(78) XG_HL_SLOT(79)
    XG_HL_SLOT(80) XG_HL_SLOT(81) XG_HL_SLOT(82) XG_HL_SLOT(83) XG_HL_SLOT(84)
    virtual unsigned int GetSlot() = 0;  // [85]
    XG_HL_SLOT(86)
    virtual int GetTeam() = 0;  // [87]
};
#undef XG_HL_SLOT

}  // namespace Quest
}  // namespace Game
}  // namespace XG

XG::Game::Quest::HighLevelEventCast* QmlIdToEventCast(int id);

namespace XG {
namespace Game {
namespace Quest {
namespace Cate {

QuestHighLevelCategory::QuestHighLevelCategory(int type) : QuestCateInterface(type), m_target30(-1) {
}

QuestHighLevelCategory::~QuestHighLevelCategory() {
}

void QuestHighLevelCategory::UpdateTarget() {
    if (m_bosses18.empty()) {
        return;
    }
    HighLevelBattle* battle = g_1415681c0;
    m_target30 = -1;
    for (int id : m_bosses18) {
        HighLevelEventCast* cast = QmlIdToEventCast(id);
        if (cast == nullptr) {
            continue;
        }
        int team = battle->m_team6f20;
        if (team != cast->GetTeam()) {
            m_state08.m_isShotOut = 0;
            m_state08.m_isHitByShot = 0;
            m_state08.m_isShotOver = 0;
            m_state08.m_isShotUnbroken = 0;
            continue;
        }
        HighLevelChara* chara = cast->GetChara();
        if (chara == nullptr) {
            continue;
        }
        m_state08.m_isHitByShot = 0;
        m_state08.m_isShotUnbroken = 0;
        if (chara->m_kind15c0 == 0x12) {
            if (chara->IsOrdOrCkdSkill()) {
                unsigned int slot = cast->GetSlot();
                if (slot < 8) {
                    HighLevelShot* shot = battle->m_shots0d140[static_cast<int>(slot)];
                    if (shot != nullptr) {
                        if (shot->IsActive()) {
                            m_state08.m_isShotOut = 1;
                            m_target30 = id;
                        } else {
                            if (IsShotOut()) {
                                m_state08.m_isShotOver = 1;
                            }
                            if (shot->GetHp() >= 0.0f) {
                                m_state08.m_isShotUnbroken = 1;
                            }
                            m_target30 = id;
                        }
                    }
                }
            }
        } else {
            m_state08.m_isShotOut = 0;
            m_state08.m_isShotOver = 0;
        }
        if (chara->m_kind15c0 == 0x1f && chara->m_skill1288 == 0x126) {
            m_state08.m_isHitByShot = 1;
            m_target30 = id;
        }
        if (m_target30 > 0) {
            break;
        }
    }
}

int QuestHighLevelCategory::GetFirstBoss() {
    if (m_bosses18.empty()) {
        return -1;
    }
    return m_bosses18[0];
}

int QuestHighLevelCategory::IsBoss(int id) {
    HighLevelQuestSystem* quest = g_1415681b8;
    for (int index : m_bosses18) {
        if (quest->m_map960 == nullptr) {
            continue;
        }
        if (index < 0 || index >= quest->m_map960->GetPlayerCount()) {
            continue;
        }
        HighLevelPlayer* boss = quest->m_map960->GetPlayer(index);
        if (boss == nullptr || !boss->IsAlive()) {
            continue;
        }
        if (id == boss->GetId()) {
            return 1;
        }
    }
    return 0;
}

int QuestHighLevelCategory::IsBossShooting() {
    HighLevelQuestSystem* quest = g_1415681b8;
    HighLevelBattle* battle = g_1415681c0;
    if (quest->m_map960 == nullptr) {
        return 0;
    }
    int index = m_target30;
    if (index < 0 || index >= quest->m_map960->GetPlayerCount()) {
        return 0;
    }
    HighLevelPlayer* boss = quest->m_map960->GetPlayer(index);
    if (boss == nullptr) {
        return 0;
    }
    int team = battle->m_team6f20;
    if (boss->GetTeam() != team) {
        return 0;
    }
    if (!IsShotOut()) {
        return 0;
    }
    if (m_state08.m_isHitByShot) {
        return 0;
    }
    return 1;
}

void QuestHighLevelCategory::FocusBoss() {
    HighLevelBattle* battle = g_1415681c0;
    unsigned int slot = battle->m_slots7c.GetLocalIndex();
    if (slot >= 14) {
        return;
    }
    HighLevelMember* member = battle->m_members3a58[static_cast<int>(slot)];
    if (member == nullptr) {
        return;
    }
    switch (GetMemberState(member)) {
    case 1:
    case 3:
        return;
    }
    if (member->m_state2134 > 1 || member->m_target2020 == nullptr) {
        if (HighLevelEventCast* cast = QmlIdToEventCast(m_target30)) {
            if (HighLevelChara* boss = cast->GetChara()) {
                member->m_camera1fd0.Focus(4, boss->m_target44, 300.0f);
            }
        }
    }
}

void QuestHighLevelCategory::vf03(void* owner, QuestCast* cast) {
    if (owner == nullptr || cast == nullptr || !(cast->m_flags304 & 8)) {
        return;
    }
    switch (g_1415681b8->GetCategory()) {
    case 4:
    case 5:
        m_bosses18.clear();
        break;
    }
    int index = cast->GetIndex();
    if (std::count(m_bosses18.begin(), m_bosses18.end(), index) == 0) {
        m_bosses18.push_back(index);
    }
}

void QuestHighLevelCategory::vf05() {
    ScaleCastsToBosses();
}

void QuestHighLevelCategory::vf06(float delta) {
    UpdateTarget();
    if (QmlIdToEventCast(m_target30) != nullptr && !(m_unknown0c & 1) && IsShotOut()) {
        FocusBoss();
    }
    HighLevelQuestSystem* quest = g_1415681b8;
    if (quest != nullptr && quest->m_flags950 != nullptr) {
        quest->m_flags950->Set(2, IsShotOut());
    }
    if (IsBossHitByShotChanged(1)) {
        System::UserLog::Send(12, 34, 0, 1);
        System::UserLog::Send(13, 19, 0, 0);
    }
}

// Identical to the other categories' slot 14; the linker keeps one copy
// (0x1407c4c00, listed with QuestGambitCategory).
void QuestHighLevelCategory::vf14() {
    HighLevelQuestSystem* quest = g_1415681b8;
    if (quest != nullptr && quest->m_flags950 != nullptr) {
        quest->m_flags950->Add(8);
    }
}

void QuestHighLevelCategory::ScaleCastsToBosses() {
    HighLevelQuestSystem* quest = g_1415681b8;
    for (int index : m_bosses18) {
        if (quest->m_map960 == nullptr) {
            return;
        }
        if (index < 0 || index >= quest->m_map960->GetPlayerCount()) {
            return;
        }
        HighLevelPlayer* boss = quest->m_map960->GetPlayer(index);
        if (boss == nullptr) {
            return;
        }
        int bossLevel = boss->m_status40.GetLevel();
        if (quest->m_map960 == nullptr) {
            continue;
        }
        unsigned int count = quest->m_map960->GetCastCount();
        for (unsigned int i = 0; i < count; ++i) {
            HighLevelCast* cast;
            if (quest->m_map960 == nullptr || (cast = quest->m_map960->GetCast(i)) == nullptr ||
                !(cast->m_flags2f8 & 0x20) || cast->m_excluded358 != 0) {
                continue;
            }
            int level = cast->m_status40.GetLevel();
            int gap = bossLevel - level;
            gap = gap > 0 ? gap : 0;
            gap = gap < 10 ? gap : 10;
            float rate = static_cast<float>(gap * 5) * 0.01f;
            rate = rate > 1.0f ? 1.0f : rate;
            rate = rate < 0.0f ? 0.0f : rate;
            float damage = 1.0f - rate;
            float defense = 1.0f - damage + 1.0f;
            if (bossLevel <= level) {
                damage = 1.0f;
                defense = 1.0f;
            }
            if (damage >= 0.0f) {
                cast->m_status40.SetDamageRate(damage);
            }
            if (damage >= 0.0f) {
                cast->m_status40.SetKiDamageRate(damage);
            }
            if (damage >= 0.0f) {
                cast->m_status40.SetStrikeDamageRate(damage);
            }
            if (damage >= 0.0f) {
                cast->m_status40.SetSuperDamageRate(damage);
            }
            if (defense >= 0.0f) {
                cast->m_status40.SetDefenseRate(defense);
            }
            if (defense >= 0.0f) {
                cast->m_status40.SetKiDefenseRate(defense);
            }
            if (defense >= 0.0f) {
                cast->m_status40.SetStrikeDefenseRate(defense);
            }
            if (defense >= 0.0f) {
                cast->m_status40.SetSuperDefenseRate(defense);
            }
            cast->Refresh(0);
        }
    }
}

}  // namespace Cate
}  // namespace Quest
}  // namespace Game
}  // namespace XG
