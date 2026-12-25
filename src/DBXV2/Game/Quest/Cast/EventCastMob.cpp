// XG::Game::Quest::Cast::EventCastMob
#include "Game/Quest/Cast/EventCastMob.h"

#include <string.h>

#include "XG/Heap.h"
#include "Game/Battle/AllstarBuffSetting.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobSound.h"
#include "Game/Quest/Cast/CastViews.h"

namespace XG {
namespace Game {
namespace Common {
float GetFrameDelta();
}  // namespace Common

namespace Quest {

int sub_1402c5b70(int category);
int sub_140818df0(int flag);
void sub_140855310(int id, int value);
void xv2p_DprintfPatched2(const char* format, ...);
void sub_140240380(int player);
void sub_14023f880(int player);
// GUESS: costume setter of a mob spec (sub_14017ab20).
void sub_14017ab20(EventMobSpec* spec, int costume);
void sub_140385160(EventMobSpec* spec, int parts);
void sub_14028b8f0(Battle::MobBodyAnim* anim, float time);

namespace Cast {

// GUESS: reports a cast that went down (sub_140814220).
void sub_140814220(EventCast* cast);
void sub_140814340(EventCast* cast);
int sub_1408185f0();
int sub_140816d60(int chara, int group);
EventCast* sub_1408147f0(Battle::Mob* mob);  // the cast of a mob
Battle::Mob* sub_140815db0(int player);      // the mob of a cast
Battle::Mob* sub_1401183c0(Battle::MobStatsB0* stats);
void sub_14014c030(void* obj, int value);
void sub_140963930(void* vfxMgr, Battle::MobVfxOwner* owner, int a, int b);
void sub_14025d290(void* mgr, Battle::Mob* mob, int flag);
void sub_140279ba0(Battle::MobVfxOwner* owner, int id);
int sub_140814da0(int group);
struct CastVfxPlayParam {
    CastVfxPlayParam()
        : m_value00(0),
          m_owner08(nullptr),
          m_pos10(Eva::EmMathConst::vZero),
          m_dir20(Eva::EmMathConst::vY),
          m_vec30(Eva::EmMathConst::vW),
          m_scale40(Eva::EmMathConst::vOne),
          m_value50(0),
          m_value54(0.0f),
          m_value58(0),
          m_value5c(0),
          m_value60(0),
          m_value64(-1),
          m_value68(0) {
        m_vec70.v = _mm_setzero_ps();
    }

    int m_value00;
    CastVfxOwner* m_owner08;
    Eva::EmVector m_pos10;
    Eva::EmVector m_dir20;
    Eva::EmVector m_vec30;
    Eva::EmVector m_scale40;
    int m_value50;
    float m_value54;
    short m_value58;
    int m_value5c;
    int m_value60;
    int m_value64;
    int m_value68;
    Eva::EmVector m_vec70;
};
void nt_effects_and_vfx_140965080(void* vfxMgr, const CastVfxPlayParam* param, int a, int b, int c, int d, int e);
extern void* g_141568368;
extern void* g_14157f960;

extern float g_141112e30;  // 2.0: down hold time

EventCastMob::EventCastMob()
    : m_value470(0),
      m_value474(-1),
      m_value478(-1),
      m_value47c(-1.0f),
      m_value480(-1.0f),
      m_value484(-1.0f),
      m_value488(-1),
      m_value48c(-1),
      m_value490(-1),
      m_value494(-1),
      m_value498(0.0f),
      m_value49c(0),
      m_value4a0(-1),
      m_value4a8(0),
      m_value4ac(0.0f),
      m_counter4b0(),
      m_value4b8(0),
      m_value580(1),
      m_monitor588(0),
      m_block5b0() {
    m_value48c = -1;
    m_value490 = -1;
    m_value4ac = 1.0f;
    m_counter4b0 = MobCastCounter();
    m_value4a8 = 0;
    ++m_counter4b0.m_count00;
}

inline EventCastMob::~EventCastMob() {
    Clear();
}

void EventCastMob::JoinAlly() {
    m_flags2f8.b3 = 0;
    UpdateControl();
    if (vf75()) {
        Battle::Mob* mob = vf37();
        if (mob != nullptr) {
            mob->vf64(0);
        }
    }
}

void EventCastMob::vf49() {
    if (m_flagWord2fc & 0x1000000) {
        m_flags2f8.b3 = 0;
    }
    EventCast::vf49();
}

void EventCastMob::vf42() {
    Battle::Mob* mob = vf37();
    if (mob != nullptr) {
        Battle::MobStatsB0 stats = mob->GetStats();
        stats.m_value50 = m_life308;
        stats.m_ki05c = m_value30c;
        stats.m_hp0bc = m_value310;
        mob->GetStats() = stats;
    }
}

void EventCastMob::vf43() {
    Battle::Mob* mob = vf37();
    if (mob != nullptr) {
        Battle::MobStatsB0 stats = mob->GetStats();
        stats.m_factor054 = m_lifeMax314;
        stats.m_maxKi060 = m_value318;
        stats.m_factor0c0 = m_value31c;
        mob->GetStats() = stats;
    }
}

void EventCastMob::UpdateControl() {
    Battle::Mob* mob = vf37();
    if (mob != nullptr) {
        if (!vf67()) {
            mob->SetControl(vf71() != 0);
        } else {
            mob->SetControl(0);
        }
    }
}

void EventCastMob::vf16() {
    if (!CanTalk()) {
        vf18();
    } else {
        vf22();
    }
}

void EventCastMob::SetQuestCharaIndex(int index, int full) {
    if (index < 0) {
        return;
    }
    int base;
    if (static_cast<unsigned int>(index) < 7) {
        base = 0x32;
    } else if (static_cast<unsigned int>(index) < 9) {
        base = 0x71;
    } else if (static_cast<unsigned int>(index) < 0x1d) {
        base = 0x83;
    } else {
        return;
    }
    m_spec40.SetQuestChara(index + base);
    CastQuestChara* chara = static_cast<CastQuestChara*>(m_spec40.GetQuestChara());
    if (chara == nullptr) {
        return;
    }
    int costume = chara->m_value04;
    m_spec40.SetChara(chara->m_chara00, 0);
    sub_14017ab20(&m_spec40, costume);
    if (full) {
        unsigned int type = chara->m_type74;
        type = type > 0 ? type : 0;
        m_spec40.SetType(type < 0xc7 ? type : 0xc7);
        m_spec40.SetSkill0(chara->m_skills94[0] >= 0 ? chara->m_skills94[0] - sub_1402c5b70(0) : -1);
        m_spec40.SetSkill1(chara->m_skills94[1] >= 0 ? chara->m_skills94[1] - sub_1402c5b70(0) : -1);
        m_spec40.SetSkill2(chara->m_skills94[2] >= 0 ? chara->m_skills94[2] - sub_1402c5b70(0) : -1);
        m_spec40.SetSkill3(chara->m_skills94[3] >= 0 ? chara->m_skills94[3] - sub_1402c5b70(0) : -1);
        m_spec40.SetSkill4(chara->m_skills94[4] >= 0 ? chara->m_skills94[4] - sub_1402c5b70(1) : -1);
        m_spec40.SetSkill5(chara->m_skills94[5] >= 0 ? chara->m_skills94[5] - sub_1402c5b70(1) : -1);
        m_spec40.SetSkill6(chara->m_skills94[6] >= 0 ? chara->m_skills94[6] - sub_1402c5b70(2) : -1);
        m_spec40.SetSkill7(chara->m_skills94[7] >= 0 ? chara->m_skills94[7] - sub_1402c5b70(4) : -1);
        m_spec40.SetSkill8(chara->m_skills94[8] >= 0 ? chara->m_skills94[8] - sub_1402c5b70(5) : -1);
    }
}

void EventCastMob::vf39(int value) {
    if (vf37() != nullptr) {
        vf08(0, value);
    }
}

void EventCastMob::vf31(int id, int kind, float damage, int keep, int player) {
    if (!(m_flagWord2fc & 0x80000)) {
        vf126(id, kind, damage, keep, player);
        return;
    }
    int direct = 1;
    int skip = 0;
    switch (kind) {
    case 0:
        direct = 1;
        break;
    case 1:
        skip = 0;
        if (IsLocal()) {
            skip = 1;
        }
        direct = 0;
        break;
    case 2:
        skip = 0;
        if (IsLocal()) {
            skip = 1;
        }
        break;
    case 3: {
        CastQuestSystem* quest = g_1415681b8;
        if (quest != nullptr) {
            if (player != quest->GetHostIndex()) {
                return;
            }
        }
        break;
    }
    case 4:
        direct = 1;
        break;
    }
    if (skip) {
        return;
    }
    if (!direct) {
        int down = 0;
        float life = m_scale3a0 - damage;
        if (!(life >= 0.0f)) {
            life = 0.0f;
            if (keep) {
                life = 0.1f;
            } else {
                down = 1;
            }
        }
        vf44(id, damage, keep);
        m_scale3a0 = life;
        if (down) {
            vf47();
        }
    } else if (!(m_flagWord2fc & 0x100000)) {
        Battle::Mob* mob = vf37();
        if (mob != nullptr) {
            mob->Damage(damage, 0.0f, 0, keep, 0, 0);
        } else {
            int down = 0;
            float life = m_life308 - damage;
            if (!(life >= 0.0f)) {
                life = 0.0f;
                if (keep) {
                    life = 0.1f;
                } else {
                    down = 1;
                }
            }
            m_life308 = life;
            vf44(id, damage, keep);
            if (down) {
                vf47();
            }
        }
    }
    switch (kind) {
    case 1: {
        Battle::Mob* mob = vf37();
        if (mob != nullptr) {
            mob->ClearLink1();
        }
        break;
    }
    case 2: {
        EventCast* cast = QmlIdToEventCast(id);
        if (cast != nullptr) {
            cast->SendAttach5Event7(cast->GetTeam());
        }
        break;
    }
    }
}

void EventCastMob::vf44(int value, float time, int extra) {
    m_flags2fc.b20 = 1;
    if ((m_flagWord2f8 & 0x80000) && IsLocal() && !(m_flagWord2fc & 0x80000)) {
        vf126(value, 1, time, extra, GetPlayerIndex());
    }
    EventCast::vf44(value, time, extra);
    m_flags2fc.b20 = 0;
}

void EventCastMob::vf26() {
    Battle::Mob* mob = vf37();
    if (mob != nullptr && mob->IsLocal() && !(m_flagWord2fc & 0x80000)) {
        mob->vf61();
    }
}

void EventCastMob::vf47() {
    if (m_flags2f8.b1) {
        return;
    }
    unsigned int flags = m_flagWord2fc;
    int already = (flags >> 11) & 1;
    int report = already ^ 1;
    if (m_state358 == 0) {
        int fresh = 1;
        if (!(0.0001f > m_value37c)) {
            fresh = 0;
        }
        report = 0;
        if (!(flags & 0x80000)) {
            report = fresh;
        }
        if (!IsSpawned()) {
            goto spawned;
        }
    }
    if (report && !m_flags2fc.b0) {
        CastDamage* stats = g_14157f958;
        if (stats != nullptr) {
            if (!(m_flagWord2f8 & 0x80000)) {
                stats->RecordDown(GetPlayerIndex());
                if (m_kind2dc == 2) {
                    stats->RecordDownEnemy();
                } else {
                    stats->RecordDownAlly();
                }
            }
            if (sub_140818df0(4) && (m_flags304 & 8)) {
                sub_140855310(0x14, 1);
            }
        }
    }
spawned:
    m_value37c = g_141112e30;
    if (!m_flags2fc.b0) {
        m_state354 = 2;
        if (m_flags2f8.b12) {
            m_state354 = 4;
        }
        if (m_flags304 & 1) {
            m_state354 = 6;
        }
        m_flags2fc.b11 = 1;
        m_flags2f8.b1 = 1;
    }
    m_value498 = 0.0f;
    if (!already && m_kind2dc == 2) {
        sub_140240380(GetPlayerIndex());
        sub_14023f880(GetPlayerIndex());
        sub_140814220(this);
    }
    EventCast::vf47();
    if (!(m_flagWord2fc & 0x80000)) {
        vf122();
    }
}

void EventCastMob::Clear() {
    std::vector<MobCastRecord28>().swap(m_list4c0);
    std::vector<MobCastRecord28>().swap(m_list4d8);
    std::vector<MobCastRecord30>().swap(m_list4f0);
    std::vector<MobCastRecord30>().swap(m_list508);
    std::vector<MobCastRecord30>().swap(m_list520);
    std::vector<MobCastRecord2c>().swap(m_list538);
    std::vector<MobCastRecord34>().swap(m_list550);
    std::vector<MobCastRecord2c>().swap(m_list568);
}


void EventCastMob::Attach(EventCast* other) {
    CastQuestSystem* quest;
    if (m_flags2fc.b7) {
        return;
    }
    m_flags2fc.b7 = 1;
    quest = g_1415681b8;
    if (!(m_flagWord2fc & 0x80000)) {
        int player = -1;
        if (other != nullptr) {
            player = other->GetPlayerIndex();
        }
        if (sub_140818590()) {
            PlayEffect(3, player, 0);
        }
    }
    if (other != nullptr) {
        if (other->m_flagWord2fc & 0x8000) {
            goto team;
        }
        m_value488 = other->GetPlayerIndex();
        Battle::Mob* mob = other->vf37();
        if (mob != nullptr) {
            m_value48c = mob->GetGroup();
            m_value490 = m_value41c;
        }
        SendAttach5Event7(other->GetTeam());
        other->vf109(GetPlayerIndex());
        if (sub_140818df0(15)) {
            CastDamage* stats = g_14157f958;
            if (stats != nullptr && m_kind2dc == 2) {
                stats->RecordAttach(m_value488);
            }
        }
    }
    quest->m_value3e4 = GetPlayerIndex();
team:
    if (m_kind2dc == 2) {
        EventCast* host = quest->m_casts960 != nullptr ? quest->m_casts960->GetHost() : nullptr;
        if (vf79(host)) {
            sub_140814340(this);
        }
    }
}

void EventCastMob::vf50(int player) {
    Attach(sub_1408147f0(g_1415681c0->GetPlayer(player)));
}

void EventCastMob::vf153(float delta) {
    int state = m_state354;
    if (state != 2 && state != 4 && state != 6) {
        return;
    }
    if (!IsSpawned()) {
        return;
    }
    Battle::Mob* mob = vf37();
    unsigned int flags = m_flagWord2f8;
    if (mob != nullptr) {
        if (flags & 0x80) {
            return;
        }
        CastBattle* battle = g_1415681c0;
        if (battle == nullptr || battle->m_field4a58 == nullptr) {
            return;
        }
        CastFieldMap* map = &battle->m_field4a58->m_map1b160;
        int index = mob->GetIndex();
        if (!(flags & 0x400)) {
            if (map->IsNear(index)) {
                m_flagWord2f8 |= 0x400;
            }
        } else if (map->IsReached(index)) {
            m_flagWord2f8 |= 0x80;
            if (m_state354 == 2) {
                m_state354 = 3;
            }
        }
        m_value498 += delta;
        if (!(m_value498 > 3.0f)) {
            return;
        }
        m_flagWord2f8 |= 0x480;
    } else {
        m_flagWord2f8 = flags | 0x480;
    }
    m_state354 = 3;
}

void EventCastMob::vf05() {
    Battle::Mob* mob = vf37();
    if (mob != nullptr) {
        Battle::MobStatusHook* hook = mob->GetStatusHook();
        if (hook != nullptr) {
            hook->SetSkin(m_skin3fc);
            if (m_value470) {
                hook->SetTint(m_value470, m_value474, m_value478, m_value47c, m_value480, m_value484);
            }
        }
        if (IsRaidBossScaled()) {
            UpdateControl();
        }
    }
}

void EventCastMob::vf04() {
    Battle::Mob* mob = vf37();
    if (mob != nullptr) {
        if (m_value390 == 0 && m_value394 == 0 && !(m_flags304 & 4)) {
            mob->ChangeState(1);
        }
        if (!mob->vf65()) {
            mob->vf17();
        }
        UpdateControl();
        vf33();
    }
}

void EventCastMob::vf18() {
    CastBattle* battle = g_1415681c0;
    if (battle == nullptr) {
        return;
    }
    unsigned int flags = m_flagWord2f8;
    m_flagWord2f8 = flags & ~0x40u;
    int team = GetTeam();
    if (team >= 0 && team < GetPlayerCount()) {
        Battle::Mob* mob = battle->GetPlayerAt(team);
        if (mob != nullptr && mob->GetEventId() == GetPlayerIndex()) {
            CastList* list = g_1415681b8->m_casts960;
            if (list != nullptr) {
                list->Release(this);
            }
            m_flags2fc.b5 = 0;
        }
    } else if (flags & 0x40) {
        xv2p_DprintfPatched2("MobDeleteError! [MobID: %d] : [Cast ID: %d]", team, GetPlayerIndex());
    }
}

__int64 EventCastMob::Get4a0() {
    return m_value4a0;
}

int EventCastMob::GetTeam() {
    if (vf94()) {
        Battle::Mob* mob = sub_140815db0(GetPlayerIndex());
        if (mob != nullptr) {
            Battle::Mob* owner = sub_1401183c0(&mob->GetStats());
            if (owner != nullptr) {
                EventCast* cast = sub_1408147f0(owner);
                if (cast != nullptr) {
                    return cast->m_team34c;
                }
            }
        }
    }
    return m_team34c;
}

Battle::Mob* EventCastMob::vf37() {
    switch (m_state358) {
    case -1:
    case 2:
    case 5:
    case 6:
        return nullptr;
    }
    if (GetTeam() < 0) {
        return nullptr;
    }
    Battle::Mob* mob = sub_140815db0(GetPlayerIndex());
    CastBattle* battle = g_1415681c0;
    if (battle != nullptr && battle->IsPaused()) {
        return nullptr;
    }
    if (!CanTalk() && GetStage() != sub_140816b70()) {
        mob = nullptr;
    }
    return mob;
}

__int64 EventCastMob::vf86() {
    if (m_spec40.GetQuestCharaId() >= 0) {
        return m_value4a0;
    }
    return -1;
}

int EventCastMob::vf83() {
    return m_value48c;
}

void EventCastMob::vf28() {
    EventCast::vf28();
    Battle::Mob* mob = vf37();
    if (mob != nullptr) {
        mob->Func9A20(1, 0);
    }
}

void EventCastMob::vf52() {
    if (m_flagWord2fc & 0x40) {
        m_value20 = 0;
        m_value24 = -1;
        m_value28 = -1;
        m_value2c = -1;
        m_value30 = -1;
        m_value34 = -1;
        EventCast::vf52();
    }
}

void EventCastMob::vf22() {
    m_flags2f8.b3 = 1;
    UpdateControl();
    if (vf75()) {
        Battle::Mob* mob = vf37();
        if (mob != nullptr) {
            mob->vf63();
        }
    }
}

void EventCastMob::vf48() {
    EventCast::vf48();
}

int EventCastMob::vf73(int player) {
    if (GetStage() == player && static_cast<unsigned int>(m_state354 - 4) > 1) {
        return 1;
    }
    return 0;
}

int EventCastMob::vf72() {
    return EventCast::vf72();
}

int EventCastMob::vf117() {
    if (vf75()) {
        Battle::Mob* mob = vf37();
        if (mob != nullptr) {
            return mob->vf62();
        }
    }
    return m_flags2f8.b1;
}

int EventCastMob::vf118() {
    if (vf75()) {
        Battle::Mob* mob = vf37();
        if (mob != nullptr) {
            return mob->FuncCFB30();
        }
    }
    return 0;
}

int EventCastMob::vf81() {
    return m_value488 == -1;
}

int EventCastMob::vf80(int player) {
    return player == m_value488;
}

int EventCastMob::vf79(EventCast* other) {
    if (other == nullptr) {
        return 0;
    }
    return vf80(other->GetPlayerIndex());
}

int EventCastMob::vf66() {
    return m_state354 == 5;
}

int EventCastMob::vf67() {
    return m_flags2f8.b3;
}

int EventCastMob::vf68() {
    Battle::Mob* mob = vf37();
    if (mob != nullptr) {
        return mob->vf65();
    }
    return m_flags2f8.b3;
}

int EventCastMob::vf111() {
    if (IsSpawned() && ((m_flagWord2f8 & 0x40) || (m_flags304 & 0x10))) {
        return 1;
    }
    if (m_flagWord2f8 & 0x10) {
        return 1;
    }
    return 0;
}

void EventCastMob::vf34() {
    SetPosition(m_block5b0.GetPos(), m_block5b0.GetDir());
}

void EventCastMob::vf23() {
    m_flagWord2f8 |= 0x400000;
}

void EventCastMob::vf12(float delta) {
    vf152(delta);
    EventCast::vf12(delta);
}

void EventCastMob::SetState(int state, int value) {
    m_flags2fc.b11 = 0;
    Revive(value);
    if (state) {
        vf41();
    }
}

void EventCastMob::vf24(float ratio, int value) {
    m_flags2fc.b11 = 0;
    Revive(value);
    float life = m_lifeMax314 * ratio;
    m_life308 = life < m_lifeMax314 ? life : m_lifeMax314;
    vf42();
}

void EventCastMob::vf145(int id) {
    Attach(QmlIdToEventCast(id));
}

void EventCastMob::vf131() {
    if (m_flagWord2fc & 0x1000000) {
        m_flags2f8.b3 = 0;
    }
}

void EventCastMob::vf130(int id, int value) {
    EventCast* cast = QmlIdToEventCast(id);
    if (cast != nullptr) {
        cast->vf130(GetPlayerIndex(), value);
    }
}

void EventCastMob::vf146(int team) {
    m_flagWord2fc |= 0x2000;
    SendAttach5Event7(team);
    SendAttach5Event8();
}

void EventCastMob::vf41() {
    EventCast::vf41();
    vf42();
}

void EventCastMob::vf64() {
    Battle::Mob* mob = vf37();
    if (mob != nullptr) {
        mob->ChangeState(0x3b);
        mob->PlayAction(0x7292);
    }
}

void EventCastMob::vf109(int value) {
    m_value494 = value;
}

void EventCastMob::vf101(float value) {
    m_value370 = value;
    Battle::Mob* mob = vf37();
    if (mob != nullptr) {
        mob->SetValue1d1c(m_value370);
    }
}

void EventCastMob::vf90(__int64 value) {
    m_value4a0 = value;
}

void EventCastMob::SetTeamSide(int side) {
    EventCast::SetTeamSide(side);
}

void EventCastMob::vf15(int unused, int code, int master, int state) {
    vf16();
    if (code != -1) {
        EventCast::vf15(unused, code, master, state);
    }
}


int EventCastMob::vf75() {
    Battle::Mob* mob = nullptr;
    int local = -1;
    if (CanTalk()) {
        return 1;
    }
    CastBattle* battle = g_1415681c0;
    if (battle != nullptr) {
        local = battle->m_local6f20;
        mob = vf37();
    }
    if ((CanTalk() || local == GetStage()) && mob != nullptr) {
        return 1;
    }
    return 0;
}

void EventCastMob::SetAction(int action, int arg) {
    if (g_1415681c0 == nullptr) {
        return;
    }
    if (sub_1408185f0()) {
        return;
    }
    unsigned int flags = m_flagWord2f8;
    if (flags & 0x40) {
        return;
    }
    if (flags & 0x10) {
        return;
    }
    CastList* list = g_1415681b8->m_casts960;
    if (list != nullptr) {
        list->Spawn(this, arg, action);
        flags = m_flagWord2f8;
    }
    m_value49c = 0;
    m_flagWord2f8 = flags | 0x40;
}


int EventCastMob::vf108(int id, int code, int master) {
    int kind = m_value40c;
    if (kind < 0) {
        return 0;
    }
    if (kind > 3) {
        if (kind != 4) {
            return 0;
        }
        EventCast* cast = QmlIdToEventCast(id);
        if (cast == nullptr) {
            return 1;
        }
        Battle::Mob* mob = cast->vf37();
        if (mob == nullptr) {
            return 1;
        }
        if (cast->m_spec40.GetQuestCharaId() < 0) {
            return 0;
        }
        if (!(mob->GetStats().m_flags00 & 0x10)) {
            return 0;
        }
        int chara = cast->m_spec40.GetChara();
        if (!sub_140816d60(chara, mob->GetGroup())) {
            return 0;
        }
        return 1;
    }
    if (code < 0 || master < 0) {
        return 0;
    }
    if (kind != code || m_value410 != master) {
        return 0;
    }
    return 1;
}



void EventCastMob::vf149(int code) {
    CastQuestSystem* quest = g_1415681b8;
    if (quest == nullptr || quest->m_casts960 == nullptr) {
        return;
    }
    EventCast* host = quest->m_casts960->GetHost();
    if (host == nullptr || code != host->GetStage()) {
        return;
    }
    if (!AppearWithEntry(0, 4, code, 0x3c, 4, nullptr, 100)) {
        JoinAlly();
    }
}

void EventCastMob::SetGoal(int code) {
    Battle::Mob* mob = vf37();
    if (mob == nullptr) {
        return;
    }
    switch (mob->GetControlKind()) {
    case 1:
    case 3: {
        if (g_1415681b8 == nullptr) {
            return;
        }
        CastBattle* battle = g_1415681c0;
        if (battle == nullptr) {
            return;
        }
        int local = battle->GetSlots()->GetLocal();
        if (local != mob->GetSlot27cc()) {
            return;
        }
        Battle::MobStatusHook* hook = mob->GetStatusHook();
        if (hook == nullptr) {
            return;
        }
        hook->SetTint(0x1a, -1, -1, -1.0f, -1.0f, -1.0f);
        m_flagWord2fc |= 0x800000;
        break;
    }
    }
}

void EventCastMob::vf65(int on, int a, int b, float x, float y, float z) {
    m_value470 = 0;
    m_value474 = -1;
    m_value478 = -1;
    m_value47c = -1.0f;
    m_value480 = -1.0f;
    m_value484 = -1.0f;
    if (on) {
        m_value47c = x;
        m_value480 = y;
        m_value484 = z;
        m_value470 = on;
        m_value474 = a;
        m_value478 = b;
    }
}

void EventCastMob::vf58(int owner, float life, float lifeMax, float value310, float ki,
                        float value30c, float life318) {
    vf119(owner);
    m_life308 = life;
    m_lifeMax314 = lifeMax;
    m_value310 = value310;
    m_value30c = value30c;
    SetKi31c(ki);
    SetLife318(life318);
    Snapshot();
}

void EventCastMob::vf56(int kind) {
    int arg = 0;
    switch (kind) {
    case 1:
        arg = 4;
        break;
    }
    if (vf75()) {
        Battle::Mob* mob = vf37();
        if (mob != nullptr) {
            vf28();
            mob->FuncDA660(8, arg);
        }
    }
}

void EventCastMob::SetSkin(int skin) {
    Battle::Mob* mob = vf37();
    if (mob != nullptr) {
        Battle::MobStatusHook* hook = mob->GetStatusHook();
        if (hook != nullptr && hook->GetSkin() != skin) {
            hook->SetSkin(skin);
        }
    }
    if (m_skin3fc != skin) {
        m_skin3fc = skin;
    }
}

void EventCastMob::vf29(int on) {
    Battle::Mob* mob = vf37();
    if (mob != nullptr) {
        mob->SetControl(on);
        if (static_cast<int>(m_flags2f8.b8) != on) {
            Battle::MobStatusHook* hook = mob->GetStatusHook();
            if (hook != nullptr) {
                hook->vf01();
            }
        }
    }
    unsigned int flags = m_flagWord2f8;
    m_flagWord2f8 = on ? (flags | 0x100) : (flags & ~0x100u);
}

void EventCastMob::vf07() {
    Battle::Mob* mob = vf37();
    if (mob == nullptr) {
        return;
    }
    CastRefresher* refresher = sub_140064940();
    if (refresher != nullptr) {
        refresher->Add(mob);
    }
    if (!(m_flagWord2f8 & 0x400000)) {
        return;
    }
    CastBattle* battle = g_1415681c0;
    if (battle == nullptr) {
        return;
    }
    int local = battle->m_local6f20;
    if (local != GetStage()) {
        return;
    }
    JoinAlly();
    m_flagWord2f8 &= ~0x400000u;
}


void EventCastMob::SetMode(int mode) {
    CastBattle* battle = g_1415681c0;
    if (battle != nullptr) {
        battle->SetTeamMode(GetTeam(), mode);
    }
    m_kind2dc = mode;
}

void EventCastMob::vf30(int on, float value) {
    EventCast::vf30(on, value);
    Battle::Mob* mob = vf37();
    if (mob != nullptr) {
        mob->SetFlag78(4, on);
    }
}

int EventCastMob::vf14(int player) {
    if (vf73(player) && (m_flagWord2f8 & 4)) {
        SendAttach2Event7();
        int team = GetTeam();
        if (team >= 0 && team < GetPlayerCount()) {
            SetAction(1, 2);
            return 1;
        }
    }
    return 0;
}

void EventCastMob::SetQuestCharaId(int id, int full) {
    if (id >= GetPlayerCount() && id < 0) {
        return;
    }
    m_spec40.SetQuestChara(id);
    CastQuestChara* chara = static_cast<CastQuestChara*>(m_spec40.GetQuestChara());
    if (chara == nullptr) {
        return;
    }
    int costume = chara->m_value04;
    int parts = chara->m_parts22;
    m_spec40.SetChara(chara->m_chara00, 0);
    sub_14017ab20(&m_spec40, costume);
    sub_140385160(&m_spec40, parts);
    if (full) {
        unsigned int type = chara->m_type74;
        type = type > 0 ? type : 0;
        m_spec40.SetType(type < 0xc7 ? type : 0xc7);
    }
}

void EventCastMob::Revive(int value) {
    int flag = 0;
    Battle::Mob* mob = vf37();
    if (mob != nullptr) {
        if (mob->IsLocal()) {
            mob->vf60();
        }
        mob->ClearFlags68Low();
        mob->GetWater().Reset();
        Battle::MobStatsB0 stats = mob->GetStats();
        flag = (stats.m_flags00 >> 5) & 1;
    } else {
        vf45();
    }
    if (value && flag) {
        vf27(-1);
    }
    float life = m_lifeMax314 * 0.01f;
    if (life > m_life308) {
        m_life308 = life;
        vf42();
    }
}

void EventCastMob::vf45() {
    CastBattle* battle = g_1415681c0;
    unsigned int flags = m_flagWord2f8;
    if (!(flags & 2)) {
        return;
    }
    m_state354 = 0;
    m_flagWord2f8 = flags & ~2u;
    if (!IsLeaving() && !(m_flagWord2f8 & 0x10000)) {
        m_state354 = 7;
        if (battle->IsGbb()) {
            m_life308 = m_lifeMax314;
            m_state354 = 9;
            SendAttach2Event7();
        }
    }
    m_flagWord2f8 &= ~0x480u;
    m_flagWord2fc &= ~0x80u;
    m_value498 = 0.0f;
    SendCharaState();
    EventCast::vf45();
    if (!(m_flagWord2fc & 0x80000)) {
        vf123(m_lifeMax314);
    }
}


namespace {
// Expands a half float (sign, 5-bit exponent, 10-bit mantissa); zero keeps its sign.
__forceinline float HalfToFloat(unsigned int half) {
    union {
        unsigned int bits;
        float value;
    } result;
    if ((half & 0x7fff) == 0) {
        result.bits = half << 16;
    } else {
        result.bits = (((half & 0xffff8000) << 3 | (half & 0x3ff)) << 13) |
                      ((((half >> 10) & 0x1f) + 0x70) * 0x800000);
    }
    return result.value;
}
}  // namespace

void EventCastMob::vf10(float delta) {
    EventCast::vf10(delta);
    Battle::Mob* mob = vf37();
    if (mob == nullptr) {
        return;
    }
    int want = m_role2d8;
    if (mob->GetControlKind() != want) {
        int charging = mob->IsRemote();
        int role = m_role2d8;
        mob->SetControlKind(role);
        if (charging && static_cast<unsigned int>(role) <= 1 && mob->GetKind2759() == 0x12) {
            int charge = static_cast<int>(HalfToFloat(mob->GetHalf275e()) * 65536.0f);
            mob->GetSub11d0().SetCharge(charge);
            Battle::MobBody* body = mob->GetBody();
            if (body != nullptr) {
                Battle::MobBodyAnim* anim = body->vf104(-1);
                if (anim != nullptr) {
                    sub_14028b8f0(anim, static_cast<float>(charge & 0xffff) * (1.0f / 65536.0f) +
                                            static_cast<float>(charge >> 16));
                }
            }
            mob->GetSub11d0().SetRate(0.0f);
        }
    }
    CastBattle* battle = g_1415681c0;
    if (battle != nullptr) {
        int mode = m_kind2dc;
        battle->SetTeamMode(GetTeam(), mode);
    }
}

void EventCastMob::SetPosition(const Eva::EmVector* pos, const Eva::EmVector* dir) {
    Battle::Mob* mob = vf37();
    if (mob != nullptr) {
        mob->SetPos(pos, 1);
        mob->SetDir(dir, 1);
        mob->SetPitch(0.0f, 1);
        xv2p_DprintfPatched2("CastMove ID[%d], Stage[%d], x[%f] y[%f] z[%f]", GetPlayerIndex(),
                             GetStage(), pos->x, pos->y, pos->z);
    }
    m_pos320 = *pos;
}

void EventCastMob::vf51(int a, int b) {
    Battle::Mob* mob = vf37();
    if (mob != nullptr) {
        if (!(m_flagWord2fc & 0x40)) {
            return;
        }
        m_value20 = 1;
        if (mob->GetGroup() == 12 && !b) {
            m_value20 = b;
        }
        m_value24 = mob->GetGroup();
        m_value28 = a;
        m_value2c = mob->GetSub11d0().GetSound();
        if (b && m_value24 == 12) {
            Battle::MobBody* body = mob->GetBody();
            if (body != nullptr) {
                m_value30 = body->vf155();
            }
            Battle::PhysVarChar* owned = mob->GetOwned();
            if (owned != nullptr) {
                m_value34 = owned->m_value110;
            }
        }
    }
    EventCast::vf51(a, b);
}

void EventCastMob::vf61(int arg) {
    if (IsLeaving()) {
        return;
    }
    if (IsBusy()) {
        Battle::Mob* mob = vf37();
        if (mob != nullptr) {
            switch (mob->GetControlKind()) {
            case 1:
            case 3: {
                CastBattle* battle = g_1415681c0;
                if (battle != nullptr) {
                    int local = battle->GetSlots()->GetLocal();
                    if (local == mob->GetSlot27cc()) {
                        Battle::MobStatusHook* hook = mob->GetStatusHook();
                        if (hook != nullptr) {
                            hook->SetTint(0x18, arg, -1, -1.0f, -1.0f, -1.0f);
                            return;
                        }
                    }
                }
                break;
            }
            }
        }
    }
    CastBattle* battle = g_1415681c0;
    CastQuestSystem* quest;
    if (battle != nullptr && (quest = g_1415681b8) != nullptr) {
        int slot = battle->GetTeamSlot(GetTeam());
        int chara = quest->GetSlotChara(slot);
        if (GetStage() == chara) {
            int value = quest->GetSlotValue(slot);
            vf15(GetStage(), value, 1, 0);
            return;
        }
    }
    vf15(GetStage(), arg, 1, 0);
}


void EventCastMob::vf60(int a, int b, const Eva::EmVector& pos, const Eva::EmVector& dir) {
    Battle::Mob* mob = vf37();
    if (mob == nullptr) {
        return;
    }
    Battle::MobSound* sound = mob->GetSound();
    if (sound != nullptr) {
        sound->PlayAt(a, b, pos, dir, 0);
    }
}

int EventCastMob::vf134(const CastPacket* packet) {
    if (packet == nullptr) {
        return 0;
    }
    for (std::vector<MobCastRecord28>::iterator it = m_list4c0.begin(); it != m_list4c0.end(); ++it) {
        if (packet->m_seq0c == it->m_seq0c) {
            MonitorLock lock(m_monitor588);
            m_list4c0.erase(it);
            break;
        }
    }
    vf47();
    return 1;
}

int EventCastMob::vf135(const CastPacket* packet) {
    if (packet == nullptr) {
        return 0;
    }
    for (std::vector<MobCastRecord28>::iterator it = m_list4d8.begin(); it != m_list4d8.end(); ++it) {
        if (packet->m_seq0c == it->m_seq0c) {
            MonitorLock lock(m_monitor588);
            m_list4d8.erase(it);
            break;
        }
    }
    vf45();
    return 1;
}

int EventCastMob::vf138(const CastPacket* packet) {
    if (packet == nullptr) {
        return 0;
    }
    for (std::vector<MobCastRecord30>::iterator it = m_list520.begin(); it != m_list520.end(); ++it) {
        if (packet->m_seq0c == it->m_seq0c) {
            MonitorLock lock(m_monitor588);
            m_list520.erase(it);
            break;
        }
    }
    const CastDamagePacket* damage = static_cast<const CastDamagePacket*>(packet);
    int id = damage->m_id18;
    int player = damage->m_player1a;
    int kind = damage->m_kind14 & 0xfff;
    int keep = (damage->m_kind14 >> 12) & 1;
    vf31(id, kind, HalfToFloat(damage->m_half16), keep, player);
    return 1;
}

int EventCastMob::vf139(const CastPacket* packet) {
    if (packet == nullptr) {
        return 0;
    }
    for (std::vector<MobCastRecord2c>::iterator it = m_list538.begin(); it != m_list538.end(); ++it) {
        if (packet->m_seq0c == it->m_seq0c) {
            MonitorLock lock(m_monitor588);
            m_list538.erase(it);
            break;
        }
    }
    m_team34c = static_cast<const CastIntPacket*>(packet)->m_value14;
    return 1;
}

int EventCastMob::vf140(const CastPacket* packet) {
    if (packet == nullptr) {
        return 0;
    }
    for (std::vector<MobCastRecord34>::iterator it = m_list550.begin(); it != m_list550.end(); ++it) {
        if (packet->m_seq0c == it->m_seq0c) {
            MonitorLock lock(m_monitor588);
            m_list550.erase(it);
            break;
        }
    }
    const CastIntPacket* values = static_cast<const CastIntPacket*>(packet);
    vf143(values->m_value14, values->m_value18, values->m_value1c);
    return 1;
}

int EventCastMob::vf141(const CastPacket* packet) {
    if (packet == nullptr) {
        return 0;
    }
    if (g_1415681b8 != nullptr) {
        const CastBytePacket* side = static_cast<const CastBytePacket*>(packet);
        SetTeamSide(side->m_value14);
        Battle::Mob* mob = vf37();
        if (mob != nullptr) {
            mob->SetSlot27cc(side->m_value14);
        }
    }
    return 1;
}


int EventCastMob::vf78() {
    Battle::Mob* mob = vf37();
    if (mob != nullptr) {
        CastBattle* battle = g_1415681c0;
        CastQuestSystem* quest;
        if (battle != nullptr && (quest = g_1415681b8) != nullptr) {
            Battle::Mob* player = battle->GetPlayerAt(battle->GetSlots()->GetLocal());
            if (player != nullptr && player->GetEventId() == GetPlayerIndex() && quest->IsWatching()) {
                return 1;
            }
        }
        switch (mob->GetControlKind()) {
        case 1:
        case 3: {
            Battle::MobStatusHook* hook = mob->GetStatusHook();
            if (hook != nullptr) {
                switch (hook->m_state78) {
                case 0x18:
                case 0x19:
                case 0x1a:
                    return 1;
                }
            }
            break;
        }
        default:
            if (static_cast<unsigned int>(mob->GetLevel() - 0xd5) <= 1) {
                return 1;
            }
            quest = g_1415681b8;
            if (quest != nullptr && quest->m_flow930->HasFlag(0x20, GetTeam())) {
                return 1;
            }
            break;
        }
    }
    if (m_state354 == 1) {
        return 1;
    }
    return m_state354 == 8;
}


namespace {
// Encodes a 32-bit float into the 16-bit half format used by CastDamagePacket / CastParamPacket.
__forceinline unsigned short FloatToHalf(float value) {
    int bits = *reinterpret_cast<int*>(&value);
    int sign = (bits >> 31) & 1;
    int exp = ((bits >> 23) & 0xff) - 0x7f;
    int mant = bits & 0x7fffff;
    if (exp < -14) {
        exp = -15;
        mant = 0;
    } else if (exp >= 16) {
        if (exp == 128) {
            if (mant != 0) {
                if ((mant >> 18) & 1) {
                    mant = (mant & 0x3ff) | 0x400;
                } else {
                    mant &= 0x3ff;
                }
            }
        } else {
            mant = 0;
        }
        exp = 16;
    } else {
        mant >>= 13;
    }
    return static_cast<unsigned short>(((static_cast<unsigned short>(exp + 15) * 0x400) & 0x7c00) |
                                       (static_cast<unsigned short>(sign) << 15) |
                                       static_cast<unsigned short>(mant));
}

// Queues a request on the quest cast network event; vf04 resends it until
// the answer arrives. The flag marks the packet, and the cast's player index
// identifies the sender.
template <class Entry, class Payload>
__forceinline void PushQueuedEntry(std::vector<Entry>& queue, const Payload* source,
                                   EventCast* cast, int flag, int id, int target) {
    Payload payload = *source;
    if (flag) {
        payload.m_flags0a |= 1;
    }
    if (cast != nullptr) {
        payload.m_player08 = static_cast<short>(cast->GetPlayerIndex());
    }
    Entry entry;
    memset(&entry.m_head, 0, sizeof(entry.m_head) + sizeof(entry.m_body));
    entry.m_limit = 0;
    entry.m_unknown = 0;
    entry.m_timer = 0;
    entry.m_interval = 0;
    entry.m_count = 0;
    entry.m_id = id;
    entry.m_target = target;
    memcpy(&entry.m_head, &payload, sizeof(payload));
    queue.push_back(entry);
}

}  // namespace

// Not in the unnamed namespace: its number in the symbol names depends on the
// path of the checkout.
void SendSpawn(Battle::NeQuestCast* net, const CastSpawnPacket* packet, EventCast* cast, int flag, int id,
               int target) {
    CastSpawnPacket payload = *packet;
    if (flag) {
        payload.m_flags0a |= 1;
    }
    if (cast != nullptr) {
        payload.m_player08 = static_cast<short>(cast->GetPlayerIndex());
    }
    Battle::NeElem88 entry;
    memset(&entry.m_head, 0, sizeof(entry.m_head) + sizeof(entry.m_body));
    entry.m_id = id;
    entry.m_limit = 0;
    entry.m_unknown = 0;
    entry.m_target = target;
    memcpy(&entry.m_head, &payload, sizeof(payload));
    entry.m_timer = 0.0f;
    entry.m_interval = 0.0f;
    entry.m_count = 0;
    net->GetSpawnQueue().push_back(entry);
}

void SendAreaChange(Battle::NeQuestCast* net, const CastAreaPacket* packet, EventCast* cast, int flag, int id,
                    int target) {
    CastAreaPacket payload = *packet;
    if (flag) {
        payload.m_flags0a |= 1;
    }
    if (cast != nullptr) {
        payload.m_player08 = static_cast<short>(cast->GetPlayerIndex());
    }
    Battle::NeElem38 entry;
    memset(&entry.m_head, 0, sizeof(entry.m_head) + sizeof(entry.m_body));
    entry.m_id = id;
    entry.m_limit = 0;
    entry.m_unknown = 0;
    entry.m_target = target;
    memcpy(&entry.m_head, &payload, sizeof(payload));
    entry.m_timer = 0.0f;
    entry.m_interval = 0.0f;
    entry.m_count = 0;
    net->GetAreaChangeQueue().push_back(entry);
}

void SendDamage(Battle::NeQuestCast* net, const CastDamagePacket* packet, EventCast* cast, int flag, int id,
                int target) {
    CastDamagePacket payload = *packet;
    if (flag) {
        payload.m_flags0a |= 1;
    }
    if (cast != nullptr) {
        payload.m_player08 = static_cast<short>(cast->GetPlayerIndex());
    }
    Battle::NeElem38 entry;
    memset(&entry.m_head, 0, sizeof(entry.m_head) + sizeof(entry.m_body));
    entry.m_id = id;
    entry.m_limit = 0;
    entry.m_unknown = 0;
    entry.m_target = target;
    memcpy(&entry.m_head, &payload, sizeof(payload));
    entry.m_timer = 0.0f;
    entry.m_interval = 0.0f;
    entry.m_count = 0;
    net->GetDamageQueue().push_back(entry);
}

void SendDead(Battle::NeQuestCast* net, const CastSimplePacket* packet, EventCast* cast, int flag, int id,
              int target) {
    CastSimplePacket payload = *packet;
    if (flag) {
        payload.m_flags0a |= 1;
    }
    if (cast != nullptr) {
        payload.m_player08 = static_cast<short>(cast->GetPlayerIndex());
    }
    Battle::NeElem30 entry;
    memset(&entry.m_head, 0, sizeof(entry.m_head) + sizeof(entry.m_body));
    entry.m_id = id;
    entry.m_limit = 0;
    entry.m_unknown = 0;
    entry.m_target = target;
    memcpy(&entry.m_head, &payload, sizeof(payload));
    entry.m_timer = 0.0f;
    entry.m_interval = 0.0f;
    entry.m_count = 0;
    net->GetDeadQueue().push_back(entry);
}

void SendEvent(Battle::NeQuestCast* net, const CastIntPacket* packet, EventCast* cast, int flag, int id,
               int target) {
    CastIntPacket payload = *packet;
    if (flag) {
        payload.m_flags0a |= 1;
    }
    if (cast != nullptr) {
        payload.m_player08 = static_cast<short>(cast->GetPlayerIndex());
    }
    Battle::NeElem3C entry;
    entry.m_id = id;
    entry.m_limit = 0;
    entry.m_unknown = 0;
    entry.m_target = target;
    memcpy(&entry.m_head, &payload, sizeof(payload));
    entry.m_timer = 0.0f;
    entry.m_interval = 0.0f;
    entry.m_count = 0;
    net->GetEventQueue().push_back(entry);
}

void SendParamater(Battle::NeQuestCast* net, const CastParamPacket* packet, EventCast* cast, int flag, int id,
                   int target) {
    CastParamPacket payload = *packet;
    if (flag) {
        payload.m_flags0a |= 1;
    }
    if (cast != nullptr) {
        payload.m_player08 = static_cast<short>(cast->GetPlayerIndex());
    }
    Battle::NeElem38 entry;
    memset(&entry.m_head, 0, sizeof(entry.m_head) + sizeof(entry.m_body));
    entry.m_id = id;
    entry.m_limit = 0;
    entry.m_unknown = 0;
    entry.m_target = target;
    memcpy(&entry.m_head, &payload, sizeof(payload));
    entry.m_timer = 0.0f;
    entry.m_interval = 0.0f;
    entry.m_count = 0;
    net->GetParamaterQueue().push_back(entry);
}

void SendRebirth(Battle::NeQuestCast* net, const CastSimplePacket* packet, EventCast* cast, int flag, int id,
                 int target) {
    CastSimplePacket payload = *packet;
    if (flag) {
        payload.m_flags0a |= 1;
    }
    if (cast != nullptr) {
        payload.m_player08 = static_cast<short>(cast->GetPlayerIndex());
    }
    Battle::NeElem30 entry;
    memset(&entry.m_head, 0, sizeof(entry.m_head) + sizeof(entry.m_body));
    entry.m_id = id;
    entry.m_limit = 0;
    entry.m_unknown = 0;
    entry.m_target = target;
    memcpy(&entry.m_head, &payload, sizeof(payload));
    entry.m_timer = 0.0f;
    entry.m_interval = 0.0f;
    entry.m_count = 0;
    net->GetRebirthQueue().push_back(entry);
}

void SendReplace(Battle::NeQuestCast* net, const CastReplacePacket* packet, EventCast* cast, int flag, int id,
                 int target) {
    CastReplacePacket payload = *packet;
    if (flag) {
        payload.m_flags0a |= 1;
    }
    if (cast != nullptr) {
        payload.m_player08 = static_cast<short>(cast->GetPlayerIndex());
    }
    Battle::NeElem34 entry;
    entry.m_id = id;
    entry.m_limit = 0;
    entry.m_unknown = 0;
    entry.m_target = target;
    memcpy(&entry.m_head, &payload, sizeof(payload));
    entry.m_timer = 0.0f;
    entry.m_interval = 0.0f;
    entry.m_count = 0;
    net->GetReplaceQueue().push_back(entry);
}

void SendRisanParentChange(Battle::NeQuestCast* net, const CastBytePacket* packet, EventCast* cast, int flag, int id,
                           int target) {
    CastBytePacket payload = *packet;
    if (flag) {
        payload.m_flags0a |= 1;
    }
    if (cast != nullptr) {
        payload.m_player08 = static_cast<short>(cast->GetPlayerIndex());
    }
    Battle::NeElem34 entry;
    entry.m_id = id;
    entry.m_limit = 0;
    entry.m_unknown = 0;
    entry.m_target = target;
    memcpy(&entry.m_head, &payload, sizeof(payload));
    entry.m_timer = 0.0f;
    entry.m_interval = 0.0f;
    entry.m_count = 0;
    net->GetRisanQueue().push_back(entry);
}

void EventCastMob::vf33() {
    Battle::Mob* mob = vf37();
    if (mob != nullptr) {
        *reinterpret_cast<Eva::EmVector*>(&m_block5b0.m_value00) = mob->GetPos1a70();
        *reinterpret_cast<Eva::EmVector*>(&m_block5b0.m_value10) = mob->GetDir();
    }
}

void EventCastMob::vf59(int a, int b) {
    Battle::Mob* mob = vf37();
    if (mob == nullptr) {
        return;
    }
    Battle::MobBody* body = mob->GetBody();
    if (body == nullptr) {
        return;
    }
    Eva::EmVector pos = Eva::EmMathConst::vZero;
    Eva::EmVector dir = Eva::EmMathConst::vX;
    body->vf66(&pos, 2);
    dir = mob->GetDir();
    vf60(a, b, pos, dir);
}

void EventCastMob::vf19(int a, int b, int c) {
    Battle::Mob* mob = vf37();
    if (mob == nullptr) {
        return;
    }
    if (mob->Func120520() && g_1415681c0 != nullptr) {
        sub_14014c030(g_1415681c0->m_unknown3ac8 + (0x4dc8 - 0x3ac8), 1);
    }
    if (a != 0) {
        mob->Func9A20(1, 0);
    }
    if (b != 0) {
        if (g_1415681c0 != nullptr && g_1415681c0->IsGbb() && mob->vf62()) {
            m_flags2fc.b3 = 1;
            mob->ChangeState(0x53);
        } else if (mob->vf62()) {
            mob->ChangeState(0xf);
        } else {
            mob->PlayAction(0);
            mob->ChangeState(1);
        }
    }
    if (c != 0) {
        sub_140963930(g_141568368, mob->GetVfxOwner(), -1, -1);
    }
    sub_14025d290(g_14157f960, mob, 1);
    Battle::MobState4E8* state = mob->GetState4e8();
    if (state != nullptr) {
        state->Func1F7850();
        state->Func1F78D0();
        state->Func1F7840();
    }
}

void EventCastMob::vf124(int old, int stage) {
    CastAreaPacket packet = {};
    packet.m_head00.m_type00 = 'H';
    packet.m_head00.m_subtype01 = 'L';
    packet.m_head00.m_session02 = 0xff;
    packet.m_seq0c = m_value580++;
    packet.m_old16 = static_cast<short>(old);
    packet.m_stage14 = static_cast<short>(stage);
    packet.m_count18 = 0;
    if (g_14157f958 != nullptr) {
        packet.m_count18 = g_14157f958->GetEntry(GetPlayerIndex())->m_value04;
    }
    Battle::NeQuestCast* net = Battle::NeQuestCast::GetInstancePtr();
    if (net != nullptr) {
        MobCastRecord30 rec;
        rec.m_limit = 3;
        rec.m_unknown = 0;
        rec.m_area = packet;
        rec.m_interval = 2.0f;
        rec.m_timer = 0.0f;
        rec.m_count = 0;
        {
            MonitorLock lock(m_monitor588);
            m_list4f0.push_back(rec);
        }
        {
            MonitorLock lock(net->GetMonitor());
            SendAreaChange(net, &packet, this, 1, 0, 2);
        }
    }
}

void EventCastMob::vf126(int id, int kind, float damage, int keep, int player) {
    CastDamagePacket packet = {};
    packet.m_head00.m_type00 = 'H';
    packet.m_head00.m_subtype01 = 'N';
    packet.m_head00.m_session02 = 0xff;
    packet.m_seq0c = m_value580++;
    packet.m_kind14 = static_cast<unsigned short>(kind & 0xfff);
    packet.m_half16 = FloatToHalf(damage);
    packet.m_id18 = static_cast<short>(id);
    packet.m_player1a = static_cast<short>(player);
    if (g_1415681b8 != nullptr && g_1415681b8->m_flow930->IsOffline()) {
        m_flagWord2fc |= 0x80000;
        vf138(&packet);
        m_flagWord2fc &= ~0x80000u;
        return;
    }
    Battle::NeQuestCast* net = Battle::NeQuestCast::GetInstancePtr();
    if (net != nullptr) {
        MobCastRecord30 rec;
        rec.m_limit = 3;
        rec.m_unknown = 0;
        rec.m_damage = packet;
        rec.m_interval = 2.0f;
        rec.m_timer = 0.0f;
        rec.m_count = 0;
        {
            MonitorLock lock(m_monitor588);
            m_list520.push_back(rec);
        }
        {
            MonitorLock lock(net->GetMonitor());
            SendDamage(net, &packet, this, 1, 0, 2);
        }
    }
}

void EventCastMob::vf122() {
    if (g_1415681b8 != nullptr && g_1415681b8->m_flow930->IsOffline()) {
        return;
    }
    CastSimplePacket packet;
    memset(&packet, 0, sizeof(packet));
    packet.m_head00.m_type00 = 'H';
    packet.m_head00.m_subtype01 = 'J';
    packet.m_head00.m_session02 = 0xff;
    packet.m_seq0c = m_value580++;
    Battle::NeQuestCast* net = Battle::NeQuestCast::GetInstancePtr();
    if (net != nullptr) {
        MobCastRecord28 rec;
        rec.m_limit = 3;
        rec.m_unknown = 0;
        rec.m_packet = packet;
        rec.m_interval = 2.0f;
        rec.m_timer = 0.0f;
        rec.m_count = 0;
        {
            MonitorLock lock(m_monitor588);
            m_list4c0.emplace_back(rec);
        }
        {
            MonitorLock lock(net->GetMonitor());
            SendDead(net, &packet, this, 1, 0, 2);
        }
    }
}

void EventCastMob::PlayEffect(int kind, int value, int extra) {
    CastIntPacket packet = {};
    packet.m_head00.m_type00 = 'H';
    packet.m_head00.m_subtype01 = 'P';
    packet.m_head00.m_session02 = 0xff;
    packet.m_seq0c = m_value580++;
    packet.m_value14 = kind;
    packet.m_value18 = value;
    packet.m_value1c = extra;
    Battle::NeQuestCast* net = Battle::NeQuestCast::GetInstancePtr();
    if (net != nullptr) {
        MobCastRecord34 rec;
        rec.m_limit = 3;
        rec.m_unknown = 0;
        rec.m_packet = packet;
        rec.m_interval = 2.0f;
        rec.m_timer = 0.0f;
        rec.m_count = 0;
        {
            MonitorLock lock(m_monitor588);
            m_list550.push_back(rec);
        }
        {
            MonitorLock lock(net->GetMonitor());
            SendEvent(net, &packet, this, 1, 0, 2);
        }
    }
}

void EventCastMob::vf125(int a, int b, float value) {
    CastParamPacket packet;
    memset(&packet, 0, sizeof(packet));
    packet.m_head00.m_type00 = 'H';
    packet.m_head00.m_subtype01 = 'M';
    packet.m_head00.m_session02 = 0xff;
    packet.m_seq0c = m_value580++;
    packet.m_value14 = a;
    packet.m_value18 = static_cast<short>(b);
    packet.m_half1a = FloatToHalf(value);
    Battle::NeQuestCast* net = Battle::NeQuestCast::GetInstancePtr();
    if (net != nullptr) {
        MobCastRecord30 rec;
        rec.m_limit = 3;
        rec.m_unknown = 0;
        rec.m_param = packet;
        rec.m_interval = 2.0f;
        rec.m_timer = 0.0f;
        rec.m_count = 0;
        {
            MonitorLock lock(m_monitor588);
            m_list508.push_back(rec);
        }
        {
            MonitorLock lock(net->GetMonitor());
            SendParamater(net, &packet, this, 1, 0, 2);
        }
    }
}

void EventCastMob::vf123(float value) {
    if (g_1415681b8 != nullptr && g_1415681b8->m_flow930->IsOffline()) {
        return;
    }
    CastSimplePacket packet = {};
    packet.m_head00.m_type00 = 'H';
    packet.m_head00.m_subtype01 = 'K';
    packet.m_head00.m_session02 = 0xff;
    packet.m_seq0c = m_value580++;
    Battle::NeQuestCast* net = Battle::NeQuestCast::GetInstancePtr();
    if (net != nullptr) {
        MobCastRecord28 rec;
        rec.m_limit = 3;
        rec.m_unknown = 0;
        rec.m_packet = packet;
        rec.m_interval = 2.0f;
        rec.m_timer = 0.0f;
        rec.m_count = 0;
        {
            MonitorLock lock(m_monitor588);
            m_list4d8.push_back(rec);
        }
        {
            MonitorLock lock(net->GetMonitor());
            SendRebirth(net, &packet, this, 1, 0, 2);
        }
    }
}

void EventCastMob::vf127(int value) {
    CastReplacePacket packet = {};
    packet.m_head00.m_type00 = 'H';
    packet.m_head00.m_subtype01 = 'O';
    packet.m_head00.m_session02 = 0xff;
    packet.m_seq0c = m_value580++;
    packet.m_value14 = value;
    if (g_1415681b8 != nullptr && g_1415681b8->m_flow930->IsOffline()) {
        m_flagWord2fc |= 0x80000;
        vf139(&packet);
        m_flagWord2fc &= ~0x80000u;
        return;
    }
    Battle::NeQuestCast* net = Battle::NeQuestCast::GetInstancePtr();
    if (net != nullptr) {
        MobCastRecord2c rec;
        rec.m_limit = 3;
        rec.m_unknown = 0;
        rec.m_packet = packet;
        rec.m_interval = 2.0f;
        rec.m_timer = 0.0f;
        rec.m_count = 0;
        {
            MonitorLock lock(m_monitor588);
            m_list538.push_back(rec);
        }
        {
            MonitorLock lock(net->GetMonitor());
            SendReplace(net, &packet, this, 1, 0, 2);
        }
    }
}

void EventCastMob::vf129(int value) {
    CastBytePacket packet = {};
    packet.m_head00.m_type00 = 'H';
    packet.m_head00.m_subtype01 = 'Q';
    packet.m_head00.m_session02 = 0xff;
    packet.m_seq0c = m_value580++;
    packet.m_value14 = static_cast<signed char>(GetSide());
    Battle::NeQuestCast* net = Battle::NeQuestCast::GetInstancePtr();
    if (net != nullptr) {
        MonitorLock lock(net->GetMonitor());
        SendRisanParentChange(net, &packet, this, 1, value, 2);
    }
}

void EventCastMob::vf143(int kind, int a, int b) {
    switch (kind) {
    case 0:
        SetFlag2f8(4, a);
        if (IsSpawned() && !(m_flagWord2fc & 0x80000)) {
            PlayEffect(0, a, 0);
        }
        break;
    case 1:
        if (b >= 0 && b == GetStage35c()) {
            return;
        }
        SetFlag2f8(4, a);
        if (IsSpawned() && !(m_flagWord2fc & 0x80000)) {
            PlayEffect(1, a, GetStage35c());
        }
        break;
    case 2:
        vf144(a, b);
        break;
    case 3:
        vf145(a);
        break;
    case 4:
        vf130(a, b);
        break;
    case 5:
        SendAttach5Event3(a, b);
        break;
    case 6:
        SendAttach5Event4(a);
        break;
    case 7:
        SendAttach5Event5(a);
        break;
    case 8:
        SetScale(a);
        break;
    case 9:
        vf146(a);
        break;
    case 10:
        vf149(a);
        break;
    case 11:
        vf150();
        break;
    case 12:
        vf131();
        break;
    }
}

int EventCastMob::vf136(const CastPacket* packet) {
    if (packet == nullptr) {
        return 0;
    }
    for (std::vector<MobCastRecord30>::iterator it = m_list4f0.begin(); it != m_list4f0.end(); ++it) {
        if (packet->m_seq0c == it->m_seq0c) {
            MonitorLock lock(m_monitor588);
            m_list4f0.erase(it);
            break;
        }
    }
    const CastAreaPacket* area = static_cast<const CastAreaPacket*>(packet);
    SetStages(area->m_stage14, area->m_old16);
    if (CanTalk() && !IsLocal()) {
        int local = sub_140816b70();
        if (local != GetStage()) {
            vf22();
            vf19(0, 1, 1);
        } else if (!IsLeaving()) {
            JoinAlly();
            if (m_role2d8 == 1 || m_role2d8 == 3) {
                Battle::Mob* mob = vf37();
                if (mob != nullptr && g_1415681c0 != nullptr && g_1415681c0->IsGbb() && mob->vf62()) {
                    mob->ChangeState(0x53);
                }
            }
        }
    }
    CastDamage* dmg = g_14157f958;
    if (dmg != nullptr) {
        dmg->SetCount(GetPlayerIndex(), static_cast<short>(area->m_count18));
    }
    CastQuestSystem* quest = g_1415681b8;
    if (quest != nullptr && quest->m_flow930->IsActive()) {
        quest->OnAreaChange(this, area->m_stage14, area->m_old16);
    }
    return 1;
}

void EventCastMob::vf11(float delta) {
    CastBattle* battle = g_1415681c0;
    CastQuestSystem* quest = g_1415681b8;
    int local = battle->m_local6f20;
    if (m_flags2f8.b5) {
        int team = GetTeam();
        if (quest->m_casts960 != nullptr && quest->m_casts960->HasTeam(team)) {
            vf14(local);
        }
    }
    if (battle->IsGbb() && !vf78() && !IsActionDone() && (m_role2d8 == 1 || m_role2d8 == 3)) {
        CastBattle* b2 = g_1415681c0;
        if (b2 != nullptr && b2->IsGbb()) {
            CastQuestSystem* q2 = g_1415681b8;
            if (q2 != nullptr) {
                EventCast* side = q2->GetCastAt(GetSide());
                if (side != nullptr) {
                    int myTeam = GetTeam();
                    if (static_cast<unsigned int>(myTeam) <= 13) {
                        int slot = (b2->GetTeamSlot(myTeam) == 1);
                        int sideTeam = side->GetTeam();
                        if (static_cast<unsigned int>(sideTeam) <= 13) {
                            if (GetStage() == q2->GetSlotChara(slot + 1) && !b2->Func156480(myTeam, sideTeam)) {
                                m_state354 = 9;
                            }
                            if (GetStage() == side->GetStage() && b2->Func156480(myTeam, sideTeam)) {
                                m_state354 = 0;
                            }
                        }
                    }
                }
            }
        }
    }
    vf153(delta);
    EventCast::vf11(delta);
}

void EventCastMob::vf57(int a, int b, int c, int usePos, int useDir) {
    CastQuestSystem* quest = g_1415681b8;
    if (quest == nullptr) {
        return;
    }
    CastVfxOwner* owner = quest->m_vfx958;
    if (owner == nullptr) {
        return;
    }
    Battle::Mob* mob = vf37();
    if (mob == nullptr) {
        return;
    }
    owner->m_body08 = mob->GetBody();
    CastVfxPlayParam param;
    param.m_owner08 = owner;
    param.m_value00 = c;
    param.m_pos10 = usePos ? mob->GetPos1a70() : Eva::EmMathConst::vZero;
    param.m_dir20 = useDir ? mob->GetDir1cd0() : Eva::EmMathConst::vZero;
    nt_effects_and_vfx_140965080(g_141568368, &param, a, b, 0, -1, -1);
    owner->m_body08 = nullptr;
}

void EventCastMob::vf120(float delta) {
    CastQuestSystem* quest = g_1415681b8;
    CastBattle* battle = g_1415681c0;
    Battle::Mob* mob = vf37();
    if (mob != nullptr) {
        if (mob->GetSlot27cc() != GetSide()) {
            SetTeamSide(mob->GetSlot27cc());
        }
    }
    int side = GetSide();
    if (quest->m_casts960 != nullptr && side >= 0) {
        EventCast* sideCast = quest->m_casts960->GetBySide(side);
        if (sideCast != nullptr) {
            int needUpdate = (sideCast->m_role2d8 == 1 || sideCast->m_role2d8 == 3) ? 1 : 0;
            if (sideCast->GetStage() != GetStage()) {
                needUpdate = 1;
            }
            if (sideCast->IsPlayerSide() || needUpdate != 0) {
                int newSide = quest->FindSideByChara(GetStage());
                if (newSide >= 0) {
                    SetTeamSide(newSide);
                    if (g_1415681c0->IsGbb() && GetSide() < 0) {
                        Battle::Mob* m = vf37();
                        if (m != nullptr) {
                            m->SetSlot27cc(newSide);
                        }
                    }
                    Battle::Mob* m2 = vf37();
                    if (m2 != nullptr) {
                        CastQuestSystem* q2 = g_1415681b8;
                        int mode3 = (q2->m_mode_a00 != nullptr) ? (q2->m_mode_a00->GetMode() == 3) : 0;
                        if (mode3 != 0) {
                            if ((q2->m_watcher_a08 != nullptr && q2->m_watcher_a08->vf20(m2->GetIndex())) ||
                                (q2->m_watcher_a08 != nullptr && q2->m_watcher_a08->vf21(m2->GetIndex()))) {
                                if (m2->GetSlot27cc() == m2->GetIndex()) {
                                    m2->SetSlot27cc(newSide);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    if (m_flags2fc.b2) {
        int newSide = quest->FindSideByChara(GetStage());
        if (newSide >= 0) {
            SetTeamSide(newSide);
        }
        m_flags2fc.b2 = 0;
    }
    if (m_flagWord2f8 & 0x4000) {
        SetTeamSide(battle->GetSlots()->GetLocal());
    }
    if (m_role2d8 == 0 || m_role2d8 == 2) {
        SetTeamSide(GetTeam());
        if (IsLocal()) {
            SetTeamSide(battle->GetSlots()->GetLocal());
        }
        Battle::Mob* m = vf37();
        if (m != nullptr) {
            m->SetSlot27cc(GetSide());
        }
    }
    if (vf111() && IsRaidBossScaled()) {
        m_value4a8 += delta;
        if (m_value4a8 > m_value4ac) {
            ++m_counter4b0.m_count00;
            m_value4a8 = 0.0f;
            vf121(0);
        }
    }
    m_flags2fc.b2 = 0;
}

void EventCastMob::SyncFlags2f8(unsigned int mask) {
    unsigned int old = m_flagWord2f8;
    if ((old & 1u) != (mask & 1u)) {
        if (mask & 1u) {
            m_flagWord2f8 |= 1u;
        } else {
            m_flagWord2f8 &= ~1u;
        }
    }
    if (((old >> 5) & 1u) != ((mask >> 5) & 1u)) {
        if ((mask >> 5) & 1u) {
            m_flagWord2f8 |= (1u << 5);
        } else {
            m_flagWord2f8 &= ~(1u << 5);
        }
    }
    if (((old >> 7) & 1u) != ((mask >> 7) & 1u)) {
        if ((mask >> 7) & 1u) {
            m_flagWord2f8 |= (1u << 7);
        } else {
            m_flagWord2f8 &= ~(1u << 7);
        }
    }
    if (((old >> 9) & 1u) != ((mask >> 9) & 1u)) {
        if ((mask >> 9) & 1u) {
            m_flagWord2f8 |= (1u << 9);
        } else {
            m_flagWord2f8 &= ~(1u << 9);
        }
    }
    if (((old >> 10) & 1u) != ((mask >> 10) & 1u)) {
        if ((mask >> 10) & 1u) {
            m_flagWord2f8 |= (1u << 10);
        } else {
            m_flagWord2f8 &= ~(1u << 10);
        }
    }
    if (((old >> 11) & 1u) != ((mask >> 11) & 1u)) {
        if ((mask >> 11) & 1u) {
            m_flagWord2f8 |= (1u << 11);
        } else {
            m_flagWord2f8 &= ~(1u << 11);
        }
    }
    if (((old >> 12) & 1u) != ((mask >> 12) & 1u)) {
        if ((mask >> 12) & 1u) {
            m_flagWord2f8 |= (1u << 12);
        } else {
            m_flagWord2f8 &= ~(1u << 12);
        }
    }
    if (((old >> 13) & 1u) != ((mask >> 13) & 1u)) {
        if ((mask >> 13) & 1u) {
            m_flagWord2f8 |= (1u << 13);
        } else {
            m_flagWord2f8 &= ~(1u << 13);
        }
    }
    if (((old >> 18) & 1u) != ((mask >> 18) & 1u)) {
        if ((mask >> 18) & 1u) {
            m_flagWord2f8 |= (1u << 18);
        } else {
            m_flagWord2f8 &= ~(1u << 18);
        }
    }
    if (((old >> 20) & 1u) != ((mask >> 20) & 1u)) {
        if ((mask >> 20) & 1u) {
            m_flagWord2f8 |= (1u << 20);
        } else {
            m_flagWord2f8 &= ~(1u << 20);
        }
    }
    if (((old >> 21) & 1u) != ((mask >> 21) & 1u)) {
        if ((mask >> 21) & 1u) {
            m_flagWord2f8 |= (1u << 21);
        } else {
            m_flagWord2f8 &= ~(1u << 21);
        }
    }
    if (((old >> 28) & 1u) != ((mask >> 28) & 1u)) {
        if ((mask >> 28) & 1u) {
            m_flagWord2f8 |= (1u << 28);
        } else {
            m_flagWord2f8 &= ~(1u << 28);
        }
    }
    if (((old >> 29) & 1u) != ((mask >> 29) & 1u)) {
        if ((mask >> 29) & 1u) {
            m_flagWord2f8 |= (1u << 29);
        } else {
            m_flagWord2f8 &= ~(1u << 29);
        }
    }
    if (((old >> 30) & 1u) != ((mask >> 30) & 1u)) {
        if ((mask >> 30) & 1u) {
            m_flagWord2f8 |= (1u << 30);
        } else {
            m_flagWord2f8 &= ~(1u << 30);
        }
    }
    if (((old >> 31) & 1u) != ((mask >> 31) & 1u)) {
        if ((mask >> 31) & 1u) {
            m_flagWord2f8 |= (1u << 31);
        } else {
            m_flagWord2f8 &= ~(1u << 31);
        }
    }
}

int EventCastMob::vf137(const CastPacket* packet) {
    if (packet == nullptr) {
        return 0;
    }
    for (std::vector<MobCastRecord30>::iterator it = m_list508.begin(); it != m_list508.end(); ++it) {
        if (packet->m_seq0c == it->m_seq0c) {
            MonitorLock lock(m_monitor588);
            m_list508.erase(it);
            break;
        }
    }
    const CastParamPacket* param = static_cast<const CastParamPacket*>(packet);
    int shortVal = param->m_value18;
    float fval = HalfToFloat(param->m_half1a);
    switch (static_cast<unsigned int>(param->m_value14)) {
    case 0: {
        int clamped = shortVal > 0 ? shortVal : 0;
        int type = clamped < 199 ? clamped : 199;
        m_spec40.SetType(type);
        vf08(1, 0);
        break;
    }
    case 1:
        m_scale3a0 = fval;
        vf42();
        break;
    case 2:
        m_value30c = fval;
        break;
    case 3:
        m_value30c = fval;
        vf42();
        break;
    case 4:
        m_value310 = fval;
        vf42();
        break;
    case 5:
        m_spec40.SetStat4(fval);
        break;
    case 6:
        m_spec40.SetStat5(fval);
        break;
    case 7:
        m_spec40.SetStat6(fval);
        break;
    case 8:
        m_spec40.SetStat7(fval);
        break;
    case 9:
        m_spec40.SetStat8(fval);
        break;
    case 10:
        m_spec40.SetStat9(fval);
        break;
    case 11:
        m_spec40.SetStat10(fval);
        break;
    case 12:
        m_spec40.SetStat11(fval);
        break;
    case 13:
        m_spec40.SetStat12(fval);
        break;
    case 14:
        m_spec40.SetStat13(fval);
        break;
    case 15:
        m_lifeMax314 = fval;
        m_spec40.SetStat0(fval);
        m_life308 = (m_lifeMax314 < m_life308) ? m_lifeMax314 : m_life308;
        break;
    case 16:
        SetLife318Spec(fval);
        m_value30c = (m_value318 < m_value30c) ? m_value318 : m_value30c;
        break;
    case 17: {
        float v = fval > 0.0f ? fval : 0.0f;
        if (v > g_141112edc) {
            v = g_141112edc;
        }
        m_value31c = v;
        m_spec40.SetStat3(v);
        m_value310 = (m_value310 < m_value31c) ? m_value310 : m_value31c;
        break;
    }
    case 18: {
        float v = fval > 0.0f ? fval : 0.0f;
        if (v > g_141112ee0) {
            v = g_141112ee0;
        }
        m_spec40.SetStat14(v);
        break;
    }
    case 19: {
        float v = fval > 0.0f ? fval : 0.0f;
        if (v > g_141112ee0) {
            v = g_141112ee0;
        }
        m_spec40.SetStat15(v);
        break;
    }
    default:
        return 1;
    }
    vf39(0);
    Refresh();
    Battle::Mob* mob = vf37();
    if (mob != nullptr) {
        mob->SetFlag70(4);
    }
    return 1;
}

void EventCastMob::vf152(float delta) {
    if (IsSpawned()) {
        SetFlag2f8(0x2000, m_flags2f8.b6);
        if (g_1415681b8 != nullptr) {
            int active;
            if (!g_1415681b8->m_flow930->IsOffline()) {
                active = !m_flags2f8.b3;
            } else {
                active = m_flags2f8.b13;
            }
            Battle::Mob* mob = vf37();
            if (mob != nullptr) {
                if (mob->vf65()) {
                    active = 0;
                }
                if (m_value49c < 0.5f && active != 0) {
                    m_value49c += delta;
                    active = 0;
                }
            }
            int flag21 = 0;
            if (m_state358 == 0) {
                flag21 = 1;
            } else if (!m_flags2f8.b3) {
                flag21 = active;
            }
            SetFlag2f8(0x200000, flag21);
        }
    }
    if (!IsSpawned() && m_flags2f8.b21) {
        m_value49c = 0.5f;
    }
    if (m_flags2f8.b4) {
        m_flags2f8.b21 = 0;
    }
    Battle::Mob* mob = vf37();
    if (mob == nullptr) {
        return;
    }
    if (IsSpawned() && IsLocalPlayerChara() && m_flags2fc.b6) {
        m_pos320 = mob->GetPos1a70();
    }
    if (IsSpawned() && m_flags2fc.b6) {
        Battle::Mob* m2 = vf37();
        if (m2 != nullptr) {
            int group = m2->GetGroup();
            m_value368 = sub_140814da0(group);
            m_value3f0 = sub_140814da0(group);
            if (m_value368 == 12) {
                Battle::MobBody* body = m2->GetBody();
                if (body != nullptr && m_value30 != body->vf155()) {
                    vf51(m_value28, 1);
                }
            }
        }
    }
    m_flags2fc.b12 = (mob->GetSub11d0().m_state3f0 == 0x30);
    if (mob->GetSub11d0().m_state3f0 == 0x32) {
        if (sub_140818590()) {
            if (IsSpawned() && !m_flags2fc.b13) {
                PlayEffect(9, GetAttach5Value(), 0);
                m_flags2fc.b13 = 1;
            }
        } else {
            if (!m_flags2fc.b13) {
                SendAttach5Event8();
            }
            m_flags2fc.b13 = 1;
        }
    } else {
        m_flags2fc.b13 = 0;
    }
    m_flags2fc.b14 = (mob->Func0CFFE0() != 0);
    if (m_timer3d8 > 0.0f) {
        if (!(mob->GetFlags58() & 0x80000000u)) {
            mob->GetFlags58() |= 0x80000000u;
        }
    } else {
        if (mob->GetFlags58() & 0x80000000u) {
            mob->GetFlags58() &= ~0x80000000u;
        }
    }
}

void EventCastMob::vf20() {
    Common::GetFrameDelta();
    if (!m_flags2f8.b5) {
        return;
    }
    int local = sub_140816b70();
    if (local != GetStage()) {
        return;
    }
    if (!vf75()) {
        return;
    }
    GetSide();
    Battle::Mob* mob = vf37();
    if (mob == nullptr) {
        return;
    }
    Battle::MobStatsB0 stats = mob->GetStats();
    m_life308 = stats.m_value50;
    m_value30c = stats.m_ki05c;
    m_lifeMax314 = stats.m_factor054;
    SetLife318(stats.m_maxKi060);
    if (m_value394 != 0) {
        int f = mob->Func0BC3B0();
        if (f != 0) {
            m_value38c |= 1;
        } else {
            m_value38c &= ~1;
        }
        m_value310 = mob->GetVal672c();
        float ki = mob->GetVal6728();
        SetKi31c(ki);
    } else {
        m_value310 = stats.m_hp0bc;
        SetKi31c(stats.m_factor0c0);
    }
    memcpy(&m_value330, stats.m_values314, 16);
    m_value340 = stats.m_values314[4];
    m_value344 = stats.m_values314[5];
    m_value348 = stats.m_values314[6];
    if (m_flagWord2f8 & 0x4000) {
        if (IsLocal() && (m_flagWord2f8 & 0x80000)) {
            m_scale3a0 = m_life308;
        }
        switch (mob->GetControlKind()) {
        case 2:
            mob->SetControlKind(0);
            break;
        case 3:
            mob->SetControlKind(1);
            break;
        }
    }
}

void EventCastMob::vf55(int a, int slot) {
    int mode = 0;
    if (a == 1) {
        mode = 4;
    }
    if (!vf75()) {
        return;
    }
    Battle::Mob* mob = vf37();
    if (mob == nullptr) {
        return;
    }
    std::vector<int> ids;
    ids.reserve(9);
    int changed = 0;
    if (slot >= 0) {
        ids.push_back(mob->Func0C7F60(slot));
        if (slot <= 6) {
            mob->FuncDA660(slot, mode);
        } else if (slot == 7) {
            unsigned int f = mob->GetFlags58();
            changed = (((f >> 15) & 1u) != (mode != 4));
            f |= (1u << 15);
            mob->GetFlags58() = f;
            if (mode == 4) {
                mob->GetFlags58() = f & ~(1u << 15);
            }
        } else if (slot == 8) {
            unsigned int f = mob->GetFlags58();
            changed = (((f >> 16) & 1u) != (mode != 4));
            f |= (1u << 16);
            mob->GetFlags58() = f;
            if (mode == 4) {
                mob->GetFlags58() = f & ~(1u << 16);
            }
        }
    } else {
        for (int i = 0; i < 9; ++i) {
            ids.push_back(mob->Func0C7F60(slot));
        }
        mob->Func0DA420(mode);
        unsigned int f = mob->GetFlags58();
        changed = (((f >> 16) & 1u) != (mode != 4));
        f |= 0x18000u;
        mob->GetFlags58() = f;
        if (mode == 4) {
            mob->GetFlags58() = f & ~0x18000u;
        }
    }
    vf19(changed, 1, 0);
    for (int i = 0; static_cast<std::size_t>(i) < ids.size(); ++i) {
        sub_140279ba0(mob->GetVfxOwner(), ids[i]);
    }
}

void EventCastMob::vf40(EventMobBattleParam* param, int reset, int copy330, int unused, int useParam) {
    (void)unused;
    CastQuestSystem* quest = g_1415681b8;
    float ki = m_value30c;
    float stamina = m_value310;
    float life = m_life308;
    if (useParam) {
        life = param->m_hpMax50;
        if (quest != nullptr && quest->IsAllstarMode()) {
            ki = param->m_kiMax5c;
            stamina = param->m_staminaMaxbc;
        }
    }
    EventCast* master = GetMaster();
    if (master != nullptr) {
        int team = master->GetTeam();
        master->m_spec40.ApplyStats(param, master->m_value390, (master->m_flags304 >> 7) & 1,
                                    master->m_value394, master->m_value398, team);
    }
    m_lifeMax314 = param->m_hp54;
    SetLife318(param->m_ki60);
    float v = param->m_staminac0;
    if (v < 0.0f) {
        v = 0.0f;
    }
    if (v > g_141112edc) {
        v = g_141112edc;
    }
    m_value31c = v;
    if (reset) {
        m_life308 = m_lifeMax314;
        m_value30c = m_value318;
        m_value310 = m_value31c;
    }
    float hpCap = param->m_hp54;
    float kiCap = param->m_ki60;
    float staminaCap = param->m_staminac0;
    param->m_hpMax50 = life;
    if (quest != nullptr && quest->IsAllstarMode()) {
        param->m_kiMax5c = ki;
        param->m_staminaMaxbc = stamina;
        Battle::AllstarBuffSetting* buff = quest->GetAllstarBuffSetting();
        if (buff != nullptr) {
            hpCap += buff->Func091950(0);
            kiCap += buff->Func091950(2);
            staminaCap += buff->Func091950(3);
        }
    }
    if (param->m_hpMax50 > hpCap) {
        param->m_hpMax50 = hpCap;
    }
    param->m_kiMax5c = ki;
    if (ki > kiCap) {
        param->m_kiMax5c = kiCap;
    }
    param->m_staminaMaxbc = stamina;
    if (stamina > staminaCap) {
        param->m_staminaMaxbc = staminaCap;
    }
    if (copy330) {
        param->m_values314[0] = m_value330;
        param->m_values314[1] = m_value334;
        param->m_values314[2] = m_value338;
        param->m_values314[3] = m_value33c;
        param->m_values314[4] = m_value340;
        param->m_values314[5] = m_value344;
        param->m_values314[6] = m_value348;
    }
    if (m_flagWord2fc & 1) {
        param->m_hpMax50 = m_lifeMax314;
        param->m_kiMax5c = m_value318;
        param->m_staminaMaxbc = m_value31c;
    }
}

void EventCastMob::vf08(int a, int b) {
    CastBattle* battle = g_1415681c0;
    if (battle == nullptr) {
        return;
    }
    if (GetTeam() < 0 || GetTeam() >= GetPlayerCount()) {
        return;
    }
    Battle::Mob* mob = vf37();
    if (mob == nullptr) {
        return;
    }
    Battle::MobStatsB0 stats = mob->GetStats();
    int team = GetTeam();
    int mobIdx = mob->GetIndex();
    CastSetup* setup = battle->GetSetup(team);
    CastSlots* slots = battle->GetSlots();
    int flag40 = setup->m_level1c & 0x40;
    int specType = m_spec40.GetType();
    int slotVal = sub_140092930(slots, mobIdx);
    stats.Func118470(specType, slots, slotVal);
    int online = g_141568310->GetSession()->IsOnline();
    int hasGbb = battle->GetGbbMap()->Func1A27C0(mob->GetIndex());
    if (hasGbb) {
        stats.m_value30c = battle->GetGbbMap()->Func1A1530(mob->GetIndex());
    }
    CastResources* res = g_141568318;
    int slotVal2 = sub_140092930(slots, mob->GetIndex());
    res->Func295890(&stats, setup, slots, flag40, online != 0, hasGbb, slotVal2);
    SetStats(reinterpret_cast<EventMobBattleParam*>(&stats));
    vf40(reinterpret_cast<EventMobBattleParam*>(&stats), a, 0, GetTeam(), 0);
    vf151(reinterpret_cast<EventMobBattleParam*>(&stats));
    mob->GetStats() = stats;
    m_snapLife45c = m_life308;
    CastRefresher* mgr = sub_140064940();
    if (mgr != nullptr) {
        int parts = m_spec40.GetParts();
        mgr->Func069D00(GetPlayerIndex(), &stats, 0, parts);
        mgr->Refresh(GetPlayerIndex());
    }
    if (a) {
        m_value30c = mob->GetStats().m_maxKi060;
        m_value310 = mob->GetStats().m_factor0c0;
        vf42();
    }
    if (b && !a) {
        vf42();
    }
}

void EventCastMob::vf06(void* target, void* source) {
    Battle::Mob* mob = static_cast<Battle::Mob*>(target);
    CastSetup* setup = static_cast<CastSetup*>(source);
    if (mob == nullptr || setup == nullptr || GetMaster() == nullptr) {
        return;
    }
    mob->SetEventId(GetPlayerIndex());
    m_value390 = (mob->GetMode40() == 1);
    m_value394 = (mob->GetMode40() == 2);
    m_value398 = (mob->GetMode40() == 3);
    Battle::MobStatsB0 stats = mob->GetStats();
    EventCast* master = GetMaster();
    if (master != nullptr) {
        master->SetStats(reinterpret_cast<EventMobBattleParam*>(&stats));
    }
    vf40(reinterpret_cast<EventMobBattleParam*>(&stats), 0, 1, mob->GetIndex(), 0);
    vf151(reinterpret_cast<EventMobBattleParam*>(&stats));
    mob->GetStats() = stats;
    if (m_value394) {
        mob->Func0BC300(stats.m_factor0c0);
        mob->Func0BCA80(stats.m_hp0bc);
        if (m_value38c & 1) {
            mob->Func0BC420();
        } else {
            mob->Func0BC400();
        }
    }
    CastRefresher* mgr = sub_140064940();
    if (mgr != nullptr) {
        int parts = m_spec40.GetParts();
        mgr->Func069D00(GetPlayerIndex(), &stats, 0, parts);
        mgr->Refresh(GetPlayerIndex());
        if (!(mob->GetStats().m_flags00 & 1) ||
            g_1415681b8->m_value_a0 >= 0x13 || g_1415681b8->m_value_a0 != 0x10) {
            setup->m_partsb4 = m_spec40.GetParts();
            setup->m_partsb8 = m_spec40.GetParts();
        }
    }
    if (m_flagWord2f8 & 2) {
        mob->vf61();
        m_state354 = 3;
    }
    mob->SetValue1d1c(m_value370);
    SetSkin(m_skin3fc);
    mob->GetStatusHook()->SetSkin(m_skin3fc);
    if (m_level2f4 & 8) {
        mob->GetFlags74() |= 0x700;
        for (unsigned int i = 0; i < 10; ++i) {
            mob->GetBody()->SetLayerWeight(i, 1.0f, 3);
        }
    } else if (m_level2f4 & 0x10) {
        unsigned int f = mob->GetFlags74();
        f |= 0x100;
        f &= ~0x400u;
        f |= 0x200;
        mob->GetFlags74() = f;
        for (unsigned int i = 0; i < 10; ++i) {
            mob->GetBody()->SetLayerWeight(i, 1.0f, 3);
        }
    }
    int tr = mob->GetControlKind();
    if ((tr == 1 || tr == 3) && !mob->IsRemote()) {
        SetTeamSide(mob->GetSlot27cc());
    }
    m_flagWord2f8 |= 1;
}

void EventCastMob::vf03() {
    CastQuestSystem* quest = g_1415681b8;
    CastBattle* battle = g_1415681c0;
    Battle::Mob* mob = vf37();
    m_flagWord2fc |= 0x40;
    if (CanTalk()) {
        if (!vf78()) {
            int local = battle->m_local6f20;
            if (local == GetStage()) {
                JoinAlly();
            } else if (battle->IsGbb()) {
                vf22();
            }
        } else if (battle->IsGbb() && m_state358 == 0 && IsPlayerSide()) {
            int local = battle->m_local6f20;
            if (local == GetStage()) {
                JoinAlly();
            } else {
                vf22();
            }
        }
    }
    if (!(m_flagWord2f8 & 8)) {
        if (mob != nullptr) {
            mob->vf64(0);
        }
    } else {
        if (mob != nullptr) {
            mob->vf63();
        }
    }
    if (IsRaidBossScaled()) {
        UpdateControl();
    } else if (mob != nullptr) {
        mob->SetControl(0);
    }
    if (vf78()) {
        CastBattle* b = g_1415681c0;
        if (b != nullptr) {
            CastQuestSystem* q = g_1415681b8;
            if (q != nullptr) {
                Battle::Mob* localMob = b->GetPlayerAt(b->GetSlots()->GetLocal());
                if (localMob != nullptr && localMob->GetEventId() == GetPlayerIndex() &&
                    q->IsWatching() && mob != nullptr &&
                    mob->GetIndex() == localMob->GetIndex()) {
                    mob->SetControl(0);
                }
            }
        }
    }
    if (m_state358 == 0 && IsPlayerSide()) {
        SetGuard(1);
        int leader = quest->m_flow930->GetLeader();
        SetTeamSide(leader);
        if (mob != nullptr) {
            mob->SetControlKind(quest->m_flow930->IsActive() ? 1 : 3);
            mob->SetSlot27cc(quest->m_flow930->GetLeader());
            CastBattle* b = g_1415681c0;
            if (b->IsGbbMode()) {
                CastQuestSystem* q = g_1415681b8;
                if (q != nullptr && q->m_mode_a00 != nullptr) {
                    int m = q->m_mode_a00->GetMode();
                    if ((m == 4 || m == 5) && q->m_demoa10 != nullptr &&
                        sub_14081e540(q->m_demoa10)) {
                        int side = q->FindSideByChara(GetStage());
                        SetTeamSide(side);
                        mob->SetSlot27cc(side);
                    }
                }
            }
            if (b->IsGbb()) {
                int side = quest->FindSideByChara(GetStage());
                if (side >= 0) {
                    SetTeamSide(side);
                    mob->SetSlot27cc(side);
                    vf129(1);
                }
            }
        }
    }
    int b10 = m_flagWord2fc & 0x400;
    int notB20 = !m_flags2f8.b20;
    int doWarp = b10 ? notB20 : 1;
    if (IsLocalPlayerChara() && (m_flagWord2fc & 8)) {
        m_flagWord2fc &= ~8u;
        doWarp = 1;
    }
    if (m_flagWord2fc & 1) {
        doWarp = 1;
    }
    if (m_flagWord2f8 & 0x80000) {
        doWarp = 1;
    }
    if (m_flagWord2f8 & 0x8000000) {
        doWarp = 0;
    }
    if (doWarp) {
        Warp(battle->m_local6f20, 1);
    } else {
        Eva::EmVector pos = m_pos320;
        Eva::EmVector dir = Eva::EmMathConst::vX;
        SetPosition(&pos, &dir);
    }
    if (!IsActionDone()) {
        vf27(m_value368);
    }
    if (mob != nullptr && !(m_flagWord2fc & 0x20)) {
        CastRefresher* mgr = sub_140064940();
        if (mgr != nullptr) {
            mgr->Func0653C0(mob, 0, -1, -1);
            m_flagWord2fc |= 0x20;
        }
    }
    if (!m_flags2f8.b3) {
        m_flags2f8.b20 = 1;
    }
    unsigned int f2fc = m_flagWord2fc;
    f2fc &= ~0x100u;
    f2fc |= 0x400u;
    m_flagWord2fc = f2fc;
    ++m_counter4b0.m_count00;
    m_value4a8 = 0.0f;
    if (GetTeam() >= 0) {
        m_value4a8 = static_cast<float>(GetTeam()) * 0.1f;
    }
}

void EventCastMob::vf27(int value) {
    Battle::Mob* mob = vf37();
    if (mob != nullptr && m_value20 != 0 && g_1415681c0 != nullptr &&
        g_1415681c0->m_mgr4a80 != nullptr) {
        CastScriptMgr* mgr = g_1415681c0->m_mgr4a80;
        int prev = mgr->GetMode();
        int act = m_value28;
        int grp = m_value24;
        if (mob->GetGroup() != grp || (mob->GetStats().m_flags00 & 0x80)) {
            mgr->SetMode(m_value2c);
            mob->AwokenCA320(act, 1, grp, 0, 0, 0, 0.0f);
            if (grp == 0xc) {
                int v30 = m_value30;
                int v34 = m_value34;
                if (v30 > -1) {
                    if (mob->GetBody() != nullptr) {
                        mob->GetBody()->vf58(v30, 0, 0.0f);
                    }
                    Battle::PhysVarChar* phys = mob->GetOwned();
                    if (phys != nullptr) {
                        phys->Func141240(0);
                        phys->Func141280(1);
                        phys->Func1412D0(v34, 0);
                    }
                }
            }
            mgr->SetMode(prev);
        }
        return;
    }
    EventCast::vf27(value);
    int action = m_value368;
    int handled = 0;
    switch (action) {
    case -1:
        return;
    case 0x12c:
    case 0x212:
        if (mob != nullptr) {
            mob->SetKind22ec(7);
            mob->AwokenCA320(-1, 1, -1, 0, 0, 0, 0.0f);
        }
        handled = 1;
        break;
    case 0x12d:
        if (mob != nullptr) {
            mob->SetKind22ec(8);
            mob->AwokenCA320(-1, 1, -1, 0, 0, 0, 0.0f);
        }
        handled = 1;
        break;
    case 0x12e:
        if (mob != nullptr) {
            mob->SetKind22ec(9);
            mob->AwokenCA320(-1, 1, -1, 0, 0, 0, 0.0f);
        }
        handled = 1;
        break;
    case 0x190:
        if (mob != nullptr) {
            mob->SetKind22ec(0xf);
            mob->AwokenCA320(-1, 1, -1, 0, 0, 0, 0.0f);
        }
        handled = 1;
        break;
    case 0x191:
        if (mob != nullptr) {
            mob->SetKind22ec(0x10);
            mob->AwokenCA320(-1, 1, -1, 0, 0, 0, 0.0f);
        }
        handled = 1;
        break;
    case 0x192:
        if (mob != nullptr) {
            mob->SetKind22ec(0x11);
            mob->AwokenCA320(0x64, 1, -1, 0, 0, 0, 0.0f);
        }
        handled = 1;
        break;
    case 0x193:
        if (mob != nullptr) {
            mob->SetKind22ec(0x12);
            mob->AwokenCA320(0x65, 1, -1, 0, 0, 0, 0.0f);
        }
        handled = 1;
        break;
    case 0x1f4:
        if (mob != nullptr) {
            mob->SetKind22ec(0x14);
            mob->AwokenCA320(-1, 1, -1, 0, 0, 0, 0.0f);
        }
        handled = 1;
        break;
    case 0x1f5:
        if (mob != nullptr) {
            mob->SetKind22ec(0x15);
            mob->AwokenCA320(-1, 1, -1, 0, 0, 0, 0.0f);
        }
        handled = 1;
        break;
    case 0x258:
        if (mob != nullptr) {
            mob->SetKind22ec(0x16);
            mob->AwokenCA320(-1, 1, -1, 0, 0, 0, 0.0f);
        }
        handled = 1;
        break;
    case 0x259:
        if (mob != nullptr) {
            mob->SetKind22ec(0x17);
            mob->AwokenCA320(-1, 1, -1, 0, 0, 0, 0.0f);
        }
        handled = 1;
        break;
    case 0x2bc:
        if (mob != nullptr) {
            mob->SetKind22ec(0x1b);
            mob->AwokenCA320(-1, 1, -1, 0, 0, 0, 0.0f);
        }
        handled = 1;
        break;
    case 0x320:
        if (mob != nullptr) {
            mob->SetKind22ec(0x1d);
            mob->AwokenCA320(-1, 1, -1, 0, 0, 0, 0.0f);
        }
        handled = 1;
        break;
    case 0x384:
        if (mob != nullptr) {
            mob->SetKind22ec(0x20);
            mob->AwokenCA320(-1, 1, -1, 0, 0, 0, 0.0f);
        }
        handled = 1;
        break;
    case 0x385:
        if (mob != nullptr) {
            mob->SetKind22ec(0x21);
            mob->AwokenCA320(-1, 1, -1, 0, 0, 0, 0.0f);
        }
        handled = 1;
        break;
    case 0x386:
        if (mob != nullptr) {
            mob->SetKind22ec(0x22);
            mob->AwokenCA320(-1, 1, -1, 0, 0, 0, 0.0f);
        }
        handled = 1;
        break;
    case 0x3e8:
        if (mob != nullptr) {
            mob->SetKind22ec(0x1f);
            mob->AwokenCA320(-1, 1, -1, 0, 0, 0, 0.0f);
        }
        handled = 1;
        break;
    case 0x44c:
        if (mob != nullptr) {
            mob->SetKind22ec(0x24);
            mob->AwokenCA320(-1, 1, -1, 0, 0, 0, 0.0f);
        }
        handled = 1;
        break;
    default:
        break;
    }
    if (sub_140817550()) {
        switch (m_value368) {
        case 0x215:
            if (mob != nullptr) {
                mob->SetKind22ec(8);
                mob->AwokenCA320(-1, 1, -1, 0, 0, 0, 0.0f);
            }
            handled = 1;
            break;
        case 0x216:
            if (mob != nullptr) {
                mob->SetKind22ec(9);
                mob->AwokenCA320(-1, 1, -1, 0, 0, 0, 0.0f);
            }
            handled = 1;
            break;
        default:
            break;
        }
    }
    if (mob != nullptr && !handled && m_value368 >= -1) {
        CastScriptMgr* mgr = g_1415681c0->m_mgr4a80;
        if (mgr != nullptr) {
            int prev = mgr->GetMode();
            mgr->SetMode(5);
            mob->AwokenCA320(action, 1, -1, 0, 0, 0, 0.0f);
            mgr->SetMode(prev);
            int grp = mob->GetGroup();
            m_value368 = sub_140814da0(grp);
            m_value3f0 = sub_140814da0(grp);
        }
    }
}

void EventCastMob::vf121(int on) {
    CastSpawnPacket packet;
    memset(&packet, 0, sizeof(packet));
    packet.m_head00.m_type00 = 'H';
    packet.m_head00.m_subtype01 = 'I';
    packet.m_head00.m_session02 = 0xff;
    packet.m_flagWord14 = m_flagWord2f8;
    float life = m_life308;
    float scale = m_scale3a0;
    float ki = m_value30c;
    float stamina = m_value310;
    Eva::EmVector pos = m_pos320;
    packet.m_life18 = life;
    packet.m_scale1c = scale;
    packet.m_kiHalf20 = FloatToHalf(ki);
    packet.m_staminaHalf22 = FloatToHalf(stamina);
    packet.m_posXHalf36 = FloatToHalf(reinterpret_cast<const float*>(&pos)[0]);
    packet.m_posYHalf38 = FloatToHalf(reinterpret_cast<const float*>(&pos)[1]);
    packet.m_posZHalf3a = FloatToHalf(reinterpret_cast<const float*>(&pos)[2]);
    packet.m_val38c_4e = static_cast<unsigned char>(m_value38c);
    memcpy(packet.m_values330_50, &m_value330, sizeof(packet.m_values330_50));
    packet.m_flag2fc6_4f = static_cast<unsigned char>((m_flagWord2fc >> 6) & 1);
    packet.m_vals24[0] = static_cast<signed char>(m_team34c);
    packet.m_vals24[1] = static_cast<signed char>(m_state354);
    packet.m_action2e = static_cast<short>(m_value368);
    int side = GetSide();
    if (m_value20 != 0) {
        packet.m_vals24[2] = static_cast<signed char>(m_value24);
        packet.m_val28_30 = static_cast<short>(m_value28);
        packet.m_vals24[3] = static_cast<signed char>(m_value2c);
        packet.m_vals24[4] = static_cast<signed char>(m_value30);
        packet.m_vals24[5] = static_cast<signed char>(m_value34);
    } else {
        packet.m_vals24[2] = -1;
    }
    CastDamage* dmg = g_14157f958;
    CastDamageEntry* entry = dmg->GetEntry(GetPlayerIndex());
    packet.m_dmg20_3c = entry->m_val20;
    packet.m_dmg24_40 = entry->m_val24;
    packet.m_dmg08Half32 = FloatToHalf(entry->m_val08);
    packet.m_dmg30Half34 = FloatToHalf(entry->m_val30);
    packet.m_dmg00_2b = entry->m_val00;
    packet.m_dmg1c_2c = entry->m_val1c;
    packet.m_dmg28_44 = static_cast<int>(entry->m_val28);
    packet.m_dmg2c_48 = static_cast<int>(entry->m_val2c);
    packet.m_dmg3c_4c = entry->m_val3c;
    packet.m_extra2d = 0xff;
    if (g_14157f0b0 != nullptr && g_14157f0b0->m_flag54 != 0) {
        packet.m_extra2d = dmg->GetSub()->m_val08;
    }
    packet.m_vals24[6] = static_cast<signed char>((m_flagWord2f8 & 0x4000) ? -1 : side);
    Battle::NeQuestCast* net = Battle::NeQuestCast::GetInstancePtr();
    if (net != nullptr) {
        MonitorLock lock(net->GetMonitor());
        SendSpawn(net, &packet, this, 0, on, 3);
    }
    if ((m_flagWord2f8 & 0x84000) == 0x84000 && sub_140816b70() == sub_140815700() && IsLocal()) {
        float hp = m_life308;
        if (hp >= 0.0f) {
            hp += 0.9999998807907104f;
        }
        float floored = static_cast<float>(static_cast<int>(hp));
        PlayEffect(8, static_cast<int>(floored), 0);
    }
}

void EventCastMob::vf13(float delta) {
    if (g_1415681b8 != nullptr && g_1415681b8->m_flow930->IsOffline()) {
        return;
    }
    {
        MonitorLock lock(m_monitor588);
        for (std::vector<MobCastRecord28>::iterator it = m_list4c0.begin(); it != m_list4c0.end(); ++it) {
            it->m_timer += delta;
            if (it->m_timer > it->m_interval) {
                it->m_timer = 0.0f;
                ++it->m_count;
                int retry = 0;
                if (static_cast<unsigned int>(it->m_count) >= static_cast<unsigned int>(it->m_limit)) {
                    it->m_count = 0;
                    if (!(it->m_unknown & 1)) {
                        it->m_unknown |= 1;
                        retry = 1;
                    }
                }
                Battle::NeQuestCast* net = Battle::NeQuestCast::GetInstancePtr();
                if (net != nullptr) {
                    MonitorLock netLock(net->GetMonitor());
                    if (this == nullptr) {
                        continue;
                    }
                    SendDead(net, &it->m_packet, this, 1, retry, 2);
                }
            }
        }
    }
    {
        MonitorLock lock(m_monitor588);
        for (std::vector<MobCastRecord28>::iterator it = m_list4d8.begin(); it != m_list4d8.end(); ++it) {
            it->m_timer += delta;
            if (it->m_timer > it->m_interval) {
                it->m_timer = 0.0f;
                ++it->m_count;
                int retry = 0;
                if (static_cast<unsigned int>(it->m_count) >= static_cast<unsigned int>(it->m_limit)) {
                    it->m_count = 0;
                    if (!(it->m_unknown & 1)) {
                        it->m_unknown |= 1;
                        retry = 1;
                    }
                }
                Battle::NeQuestCast* net = Battle::NeQuestCast::GetInstancePtr();
                if (net != nullptr) {
                    MonitorLock netLock(net->GetMonitor());
                    if (this == nullptr) {
                        continue;
                    }
                    SendRebirth(net, &it->m_packet, this, 1, retry, 2);
                }
            }
        }
    }
    {
        MonitorLock lock(m_monitor588);
        for (std::vector<MobCastRecord30>::iterator it = m_list4f0.begin(); it != m_list4f0.end(); ++it) {
            it->m_timer += delta;
            if (it->m_timer > it->m_interval) {
                it->m_timer = 0.0f;
                ++it->m_count;
                int retry = 0;
                if (static_cast<unsigned int>(it->m_count) >= static_cast<unsigned int>(it->m_limit)) {
                    it->m_count = 0;
                    if (!(it->m_unknown & 1)) {
                        it->m_unknown |= 1;
                        retry = 1;
                    }
                }
                Battle::NeQuestCast* net = Battle::NeQuestCast::GetInstancePtr();
                if (net != nullptr) {
                    MonitorLock netLock(net->GetMonitor());
                    if (this == nullptr) {
                        continue;
                    }
                    SendAreaChange(net, &it->m_area, this, 1, retry, 2);
                }
            }
        }
    }
    {
        MonitorLock lock(m_monitor588);
        for (std::vector<MobCastRecord30>::iterator it = m_list508.begin(); it != m_list508.end(); ++it) {
            it->m_timer += delta;
            if (it->m_timer > it->m_interval) {
                it->m_timer = 0.0f;
                ++it->m_count;
                int retry = 0;
                if (static_cast<unsigned int>(it->m_count) >= static_cast<unsigned int>(it->m_limit)) {
                    it->m_count = 0;
                    if (!(it->m_unknown & 1)) {
                        it->m_unknown |= 1;
                        retry = 1;
                    }
                }
                Battle::NeQuestCast* net = Battle::NeQuestCast::GetInstancePtr();
                if (net != nullptr) {
                    MonitorLock netLock(net->GetMonitor());
                    if (this == nullptr) {
                        continue;
                    }
                    SendParamater(net, &it->m_param, this, 1, retry, 2);
                }
            }
        }
    }
    {
        MonitorLock lock(m_monitor588);
        for (std::vector<MobCastRecord30>::iterator it = m_list520.begin(); it != m_list520.end(); ++it) {
            it->m_timer += delta;
            if (it->m_timer > it->m_interval) {
                it->m_timer = 0.0f;
                ++it->m_count;
                int retry = 0;
                if (static_cast<unsigned int>(it->m_count) >= static_cast<unsigned int>(it->m_limit)) {
                    it->m_count = 0;
                    if (!(it->m_unknown & 1)) {
                        it->m_unknown |= 1;
                        retry = 1;
                    }
                }
                Battle::NeQuestCast* net = Battle::NeQuestCast::GetInstancePtr();
                if (net != nullptr) {
                    MonitorLock netLock(net->GetMonitor());
                    if (this == nullptr) {
                        continue;
                    }
                    SendDamage(net, &it->m_damage, this, 1, retry, 2);
                }
            }
        }
    }
    {
        MonitorLock lock(m_monitor588);
        for (std::vector<MobCastRecord2c>::iterator it = m_list538.begin(); it != m_list538.end(); ++it) {
            it->m_timer += delta;
            if (it->m_timer > it->m_interval) {
                it->m_timer = 0.0f;
                ++it->m_count;
                int retry = 0;
                if (static_cast<unsigned int>(it->m_count) >= static_cast<unsigned int>(it->m_limit)) {
                    it->m_count = 0;
                    if (!(it->m_unknown & 1)) {
                        it->m_unknown |= 1;
                        retry = 1;
                    }
                }
                Battle::NeQuestCast* net = Battle::NeQuestCast::GetInstancePtr();
                if (net != nullptr) {
                    MonitorLock netLock(net->GetMonitor());
                    if (this == nullptr) {
                        continue;
                    }
                    SendReplace(net, &it->m_packet, this, 1, retry, 2);
                }
            }
        }
    }
    {
        MonitorLock lock(m_monitor588);
        for (std::vector<MobCastRecord34>::iterator it = m_list550.begin(); it != m_list550.end(); ++it) {
            it->m_timer += delta;
            if (it->m_timer > it->m_interval) {
                it->m_timer = 0.0f;
                ++it->m_count;
                int retry = 0;
                if (static_cast<unsigned int>(it->m_count) >= static_cast<unsigned int>(it->m_limit)) {
                    it->m_count = 0;
                    if (!(it->m_unknown & 1)) {
                        it->m_unknown |= 1;
                        retry = 1;
                    }
                }
                Battle::NeQuestCast* net = Battle::NeQuestCast::GetInstancePtr();
                if (net != nullptr) {
                    MonitorLock netLock(net->GetMonitor());
                    if (this == nullptr) {
                        continue;
                    }
                    SendEvent(net, &it->m_packet, this, 1, retry, 2);
                }
            }
        }
    }
    {
        MonitorLock lock(m_monitor588);
        for (std::vector<MobCastRecord2c>::iterator it = m_list568.begin(); it != m_list568.end(); ++it) {
            it->m_timer += delta;
            if (it->m_timer > it->m_interval) {
                it->m_timer = 0.0f;
                ++it->m_count;
                int retry = 0;
                if (static_cast<unsigned int>(it->m_count) >= static_cast<unsigned int>(it->m_limit)) {
                    it->m_count = 0;
                    if (!(it->m_unknown & 1)) {
                        it->m_unknown |= 1;
                        retry = 1;
                    }
                }
                Battle::NeQuestCast* net = Battle::NeQuestCast::GetInstancePtr();
                if (net != nullptr) {
                    MonitorLock netLock(net->GetMonitor());
                    if (this == nullptr) {
                        continue;
                    }
                    SendRisanParentChange(net, &it->m_byte, this, 1, retry, 2);
                }
            }
        }
    }
}

int EventCastMob::vf133(const CastPacket* packet) {
    if (packet == nullptr) {
        return 0;
    }
    const CastSpawnPacket* spawn = static_cast<const CastSpawnPacket*>(packet);
    CastQuestSystem* quest = g_1415681b8;
    if (quest != nullptr) {
        float scale = spawn->m_scale1c;
        float life = spawn->m_life18;
        Eva::EmVector pos = Eva::EmMathConst::vZero;
        float ki = HalfToFloat(spawn->m_kiHalf20);
        float stamina = HalfToFloat(spawn->m_staminaHalf22);
        reinterpret_cast<float*>(&pos)[0] = HalfToFloat(spawn->m_posXHalf36);
        reinterpret_cast<float*>(&pos)[1] = HalfToFloat(spawn->m_posYHalf38);
        reinterpret_cast<float*>(&pos)[2] = HalfToFloat(spawn->m_posZHalf3a);
        if (!(m_flagWord2f8 & 0x4000)) {
            m_value30c = ki;
            m_value310 = stamina;
            m_life308 = life;
            m_value38c = static_cast<char>(spawn->m_val38c_4e);
            if (!(m_flagWord2f8 & 0x80000)) {
                m_scale3a0 = scale;
            }
            if (static_cast<unsigned char>(spawn->m_vals24[1]) <= 9) {
                m_state354 = spawn->m_vals24[1];
            }
            if (spawn->m_flag2fc6_4f != 0) {
                if (spawn->m_vals24[2] >= 0) {
                    m_value20 = 1;
                    m_value24 = spawn->m_vals24[2];
                    m_value28 = spawn->m_val28_30;
                    m_value2c = spawn->m_vals24[3];
                    m_value30 = spawn->m_vals24[4];
                    m_value34 = spawn->m_vals24[5];
                } else {
                    m_value20 = 0;
                    m_value24 = -1;
                    m_value28 = -1;
                    m_value2c = -1;
                    m_value30 = -1;
                    m_value34 = -1;
                }
                if (spawn->m_action2e >= 0) {
                    if (m_value368 != spawn->m_action2e) {
                        EventCast::vf27(spawn->m_action2e);
                    }
                    Battle::Mob* mob = vf37();
                    if (mob != nullptr && !(mob->GetStats().m_flags00 & 0x10)) {
                        int act = spawn->m_action2e;
                        if (act != mob->GetGroup()) {
                            vf27(act);
                        }
                    }
                } else {
                    Battle::Mob* mob = vf37();
                    if ((mob == nullptr || (mob->GetStats().m_flags00 & 0x90) != 0x90) &&
                        !(m_flagWord2f8 & 0x80000)) {
                        EventCast::vf28();
                        Battle::Mob* mob2 = vf37();
                        if (mob2 != nullptr && (mob2->GetStats().m_flags00 & 0x10) &&
                            mob2->GetGroup() != -1) {
                            mob2->Func9A20(1, 0);
                        }
                    }
                }
            }
            if (spawn->m_vals24[6] >= 0) {
                SetTeamSide(spawn->m_vals24[6]);
                int leaderSide = quest->m_flow930->GetLeaderSide();
                if (GetSide() != leaderSide) {
                    m_pos320 = pos;
                }
            }
            m_value330 = spawn->m_values330_50[0];
            m_value334 = spawn->m_values330_50[1];
            m_value338 = spawn->m_values330_50[2];
            m_value33c = spawn->m_values330_50[3];
            m_value340 = spawn->m_values330_50[4];
            m_value344 = spawn->m_values330_50[5];
            m_value348 = spawn->m_values330_50[6];
        } else if (m_flagWord2fc & 0x8000) {
            EventCast* cast = QmlIdToEventCast(static_cast<signed char>(spawn->m_head00.m_session02));
            if (cast != nullptr && (cast->m_flagWord2f8 & 0x80000)) {
                cast->m_life308 = life;
                Battle::Mob* mob = cast->vf37();
                if (mob != nullptr) {
                    union {
                        float f;
                        struct {
                            unsigned int low : 31;
                            unsigned int sign : 1;
                        } bits;
                    } diff;
                    diff.f = mob->GetStats().m_value50 - cast->m_life308;
                    diff.bits.sign = 0;
                    if (diff.f > 10.0f) {
                        Battle::MobStatsB0 stats = mob->GetStats();
                        stats.m_value50 = cast->m_life308;
                        mob->GetStats() = stats;
                    }
                }
            }
        }
        if (spawn->m_vals24[0] >= 0) {
            m_team34c = spawn->m_vals24[0];
        }
        if (!sub_140818ac0()) {
            int leaderSide = quest->m_flow930->GetLeaderSide();
            if (GetSide() != leaderSide) {
                CastDamage* dmg = g_14157f958;
                float v20 = spawn->m_dmg20_3c;
                unsigned int v00 = spawn->m_dmg00_2b;
                float v24 = spawn->m_dmg24_40;
                float v08 = HalfToFloat(spawn->m_dmg08Half32);
                float v30 = HalfToFloat(spawn->m_dmg30Half34);
                dmg->Func7FA3D0(GetPlayerIndex(), v08);
                dmg->Func7FA250(GetPlayerIndex(), v20);
                dmg->Func7FA350(GetPlayerIndex(), v24);
                dmg->Func7F9F50(GetPlayerIndex(), v00);
                dmg->Func7FA450(GetPlayerIndex(), v30);
                unsigned int v1c = spawn->m_dmg1c_2c;
                dmg->Func7FA170(GetPlayerIndex(), v1c);
                float v28 = static_cast<float>(spawn->m_dmg28_44);
                dmg->Func7FA070(GetPlayerIndex(), v28);
                float v2c = static_cast<float>(spawn->m_dmg2c_48);
                dmg->Func7FA0F0(GetPlayerIndex(), v2c);
                dmg->Func7FA2D0(GetPlayerIndex(), spawn->m_dmg3c_4c);
            }
        }
        if (m_state358 != 0 && g_14157f0b0 != nullptr && g_14157f0b0->m_flag54 == 0 &&
            spawn->m_extra2d != 0xff) {
            g_14157f958->Func7FA1F0(spawn->m_extra2d);
        }
    }
    vf142(spawn->m_flagWord14);
    return 1;
}

}  // namespace Cast
}  // namespace Quest
}  // namespace Game
}  // namespace XG
