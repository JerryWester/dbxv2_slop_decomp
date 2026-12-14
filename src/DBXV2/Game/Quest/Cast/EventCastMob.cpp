// XG::Game::Quest::Cast::EventCastMob
#include "Game/Quest/Cast/EventCastMob.h"

#include "XG/Heap.h"
#include "Game/Battle/Mob.h"
#include "Game/Quest/Cast/CastViews.h"

namespace XG {
namespace Game {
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
        stats.m_value05c = m_value30c;
        stats.m_hp0bc = m_value310;
        mob->GetStats() = stats;
    }
}

void EventCastMob::vf43() {
    Battle::Mob* mob = vf37();
    if (mob != nullptr) {
        Battle::MobStatsB0 stats = mob->GetStats();
        stats.m_factor054 = m_lifeMax314;
        stats.m_factor060 = m_value318;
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
    if (mob != nullptr && mob->FuncD0210() && !(m_flagWord2fc & 0x80000)) {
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
            mob->Awoken4570(1);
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
    if (!CanTalk() && GetCharaCode() != sub_140816b70()) {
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
    if (GetCharaCode() == player && static_cast<unsigned int>(m_state354 - 4) > 1) {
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
        mob->Awoken4570(0x3b);
        mob->Awoken3BE0(0x7292);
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
    if ((CanTalk() || local == GetCharaCode()) && mob != nullptr) {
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
    if (host == nullptr || code != host->GetCharaCode()) {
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
    switch (mob->GetTraining()) {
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
    if (mob == nullptr) {
        return;
    }
    mob->SetControl(on);
    if (static_cast<int>(m_flags2f8.b8) == on) {
        return;
    }
    Battle::MobStatusHook* hook = mob->GetStatusHook();
    if (hook == nullptr) {
        return;
    }
    hook->vf01();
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
    if (local != GetCharaCode()) {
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
        if (mob->FuncD0210()) {
            mob->vf60();
        }
        mob->ClearFlags68Low();
        mob->GetSub1cf0().Reset();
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
inline float HalfToFloat(unsigned int half) {
    union {
        unsigned int bits;
        float value;
    } result;
    if ((half & 0x7fff) == 0) {
        result.bits = half << 16;
    } else {
        int exponent = static_cast<int>((half >> 10) & 0x1f) - 15 + 127;
        result.bits = (((half & 0xffff8000) << 3 | (half & 0x3ff)) << 13) | (exponent << 23);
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
    if (mob->GetTraining() != want) {
        int charging = mob->FuncD02D0();
        int role = m_role2d8;
        mob->SetTraining(role);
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
        mob->SetHeight(0.0f, 1);
        xv2p_DprintfPatched2("CastMove ID[%d], Stage[%d], x[%f] y[%f] z[%f]", GetPlayerIndex(),
                             GetCharaCode(), pos->x, pos->y, pos->z);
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
            switch (mob->GetTraining()) {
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
        if (GetCharaCode() == chara) {
            int value = quest->GetSlotValue(slot);
            vf15(GetCharaCode(), value, 1, 0);
            return;
        }
    }
    vf15(GetCharaCode(), arg, 1, 0);
}

}  // namespace Cast
}  // namespace Quest
}  // namespace Game
}  // namespace XG
