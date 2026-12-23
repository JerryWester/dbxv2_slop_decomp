// The conditions and actions of the quest scripts: two functions with one
// switch each. The runner (EventTable) asks for the conditions of an event
// and, when all of them hold, runs its actions in order.
//
// Both functions are partial on purpose: the cases marked "left out" were not
// read and are not part of this project.
#include "Game/Quest/QuestCommands.h"

#include "Game/Battle/HudCockpit.h"
#include "Game/Battle/HudSub_34.h"
#include "Game/Common/ScrFade.h"
#include "Game/Demo/MainSystem.h"
#include "Game/Menu/OggyBase.h"
#include "Game/Quest/AreaChange.h"
#include "Game/Quest/Cast/CastViews.h"
#include "Game/Quest/Style/StyleShenronBattle.h"
#include "XG/Monitor.h"

int nt_training_qol_140092050(const void* local);  // 0x140092050: the slot of the local player

namespace XG {
namespace Game {
namespace Common {
float GetFrameDelta();
int GetFirstSkillId(int category);
extern ScrFade* g_141568230;
}  // namespace Common
namespace Demo {
extern MainSystem* g_1415681e0;
}  // namespace Demo

namespace Quest {

using Cast::EventCast;

void xv2p_DprintfPatched2(const char* format, ...);  // debug print

// Views of the services that the commands use, only with the members that
// they touch. GUESS: all names.

struct CommandMobBody {
    virtual void vf00(), vf01(), vf02(), vf03(), vf04(), vf05(), vf06(), vf07();
    virtual void vf08(), vf09(), vf10(), vf11(), vf12(), vf13(), vf14(), vf15();
    virtual void vf16(), vf17(), vf18(), vf19(), vf20(), vf21(), vf22(), vf23();
    virtual void vf24(), vf25(), vf26(), vf27(), vf28(), vf29(), vf30(), vf31();
    virtual int GetRace();  // [32]
};
struct CommandBcs {
    unsigned char m_unknown00[0x2d];
    signed char m_sex2d;
};

// Battle::Mob. Its own header keeps most of these private.
struct CommandMob {
    const CommandBcs* GetBcs() const;  // 0x1400c8290
    int GetSkillType() const;          // 0x1400c87a0
    int GetRunningSkillIndex() const;  // 0x1400c87f0
    int GetFormKind() const;           // 0x1400c8bb0
    void SetControl(int enable);       // 0x1400d9990

    // The one it aims at.
    CommandMob* GetTarget() const { return m_targetKind2134 <= 1 ? m_target2020 : nullptr; }

    unsigned char m_unknown0000[0x44];
    int m_index44;
    unsigned char m_unknown0048[0xb0 - 0x48];
    unsigned int m_flagsb0;
    unsigned char m_unknown00b4[0x4d8 - 0xb4];
    CommandMobBody* m_body4d8;
    unsigned char m_unknown04e0[0x2020 - 0x4e0];
    CommandMob* m_target2020;
    unsigned char m_unknown2028[0x2134 - 0x2028];
    unsigned int m_targetKind2134;
    unsigned char m_unknown2138[0x2300 - 0x2138];
    int m_cast2300;
};

struct CommandBattleTime {
    float GetLimit() const;    // 0x14017aa90
    float GetElapsed() const;  // 0x14017aaa0
    unsigned char m_unknown00[0x7c - 0x58];
};
struct CommandBall {
    unsigned char m_unknown00[8];
    int m_holder08;
};
struct CommandBalls {
    CommandBall* Get(unsigned int index);  // 0x1401f3ba0
};
struct CommandBattleState {
    int GetPhase();       // 0x140181ba0
    int AreFilesReady();  // 0x140182590

    unsigned char m_unknown00[0x24];
    int m_value24;
    unsigned char m_unknown28[0x34 - 0x28];
    int m_value34;
};
struct CommandCrystals {
    int GetValue(int item);  // 0x1401a1e80
};
struct CommandInput {
    int GetKind(int which);                // 0x14007d6e0
    int Test(int first, int second, int third);  // 0x140101360
};

// The battle system (dat_1415681c0).
struct CommandBattle {
    int IsGbb();                         // 0x140155f70
    int IsSameSide(int first, int second);  // 0x140156480

    CommandMob* GetPlayer(unsigned int index) { return index < 14 ? m_players3a58[index] : nullptr; }
    CommandMob* GetLocalPlayer() { return GetPlayer(nt_training_qol_140092050(m_local7c)); }

    unsigned char m_unknown0000[0x58];
    CommandBattleTime m_time58;
    unsigned char m_local7c[0x3a58 - 0x7c];
    CommandMob* m_players3a58[14];
    unsigned char m_unknown3ac8[0x3bb0 - 0x3ac8];
    CommandInput* m_input3bb0;
    unsigned char m_unknown3bb8[0x4a58 - 0x3bb8];
    Battle::HudCockpit* m_hud4a58;
    unsigned char m_unknown4a60[0x4a70 - 0x4a60];
    CommandBalls* m_balls4a70;
    unsigned char m_unknown4a78[0x4a80 - 0x4a78];
    CommandBattleState* m_state4a80;
    unsigned char m_unknown4a88[0xd5e0 - 0x4a88];
    CommandCrystals m_crystalsd5e0;
};
extern CommandBattle* g_1415681c0;

struct CommandFlow {
    int GetCount();  // 0x140805db0
};
struct CommandTalk {
    int IsFinished(int talk);      // 0x140803ca0
    int IsChoiceMade(int talk);    // 0x140803db0
    int IsVoiceFinished(int line);  // 0x140803e40
};
struct CommandObjects {
    int GetCount();  // 0x1408010f0
};
struct CommandCasts : Cast::CastList {
    EventCast* GetMob(unsigned int index);  // 0x1407e3000
    unsigned int GetMobCount();             // 0x1407e3080
};
struct CommandGiant {
    unsigned char m_unknown00[0x28];
    float m_ownLife28;
    float m_life2c;
};
struct CommandGiants {
    CommandGiant* GetErode();  // 0x1402510f0
    CommandGiant* GetRaid();   // 0x140361260
};
struct CommandLock {
    explicit CommandLock(XG::Monitor& monitor) : m_monitor(monitor) { m_monitor.Lock(); }
    ~CommandLock() { m_monitor.Unlock(); }
    XG::Monitor& m_monitor;
};
struct CommandAsync : XG::Monitor {
    unsigned char m_unknown28[0x30 - sizeof(XG::Monitor)];
    bool m_isWaiting30;
    bool m_isDone31;
};
struct CommandPair {
    int m_type00;
    int m_number04;
};
struct CommandLists {
    int m_kind00;
    int m_value04;
    std::vector<CommandPair> m_first08;
    std::vector<CommandPair> m_second20;
};
// Style::StyleShenronBattle with its private members.
struct CommandShenron {
    int GetErodeState();  // 0x140821330

    unsigned char m_unknown00[0x10];
    int m_mode10;
    int m_count14;
};

// The quest system (dat_1415681b8).
struct CommandQuest {
    CommandAsync* GetAsync();                             // 0x14080dbe0
    CommandLists* GetLists();                             // 0x14080e010
    int Test42(int first, int second, int third);         // 0x14080eec0
    int IsLeader();                                       // 0x14080ef20
    void SetFlag(int flag, int on);                       // 0x140812590
    void* FindNear(int id);                               // 0x140813f80
    int IsDemoRunning();                                  // 0x140155da0

    int GetCastCount() { return m_casts960 != nullptr ? m_casts960->GetCount() : 0; }
    EventCast* GetCast(int index) {
        if (m_casts960 != nullptr && index >= 0 && index < m_casts960->GetCount()) {
            return m_casts960->Get(index);
        }
        return nullptr;
    }
    EventCast* GetHost() { return m_casts960 != nullptr ? m_casts960->GetHost() : nullptr; }
    int GetHostIndex() {
        EventCast* host = GetHost();
        return host != nullptr ? host->GetPlayerIndex() : -1;
    }
    unsigned int GetMobCount() { return m_casts960 != nullptr ? m_casts960->GetMobCount() : 0; }
    EventCast* GetMob(unsigned int index) { return m_casts960 != nullptr ? m_casts960->GetMob(index) : nullptr; }
    int HasState(int bit) const { return static_cast<int>(m_flagsc8 >> bit) & 1; }
    int GetFlag(int index) { return static_cast<unsigned int>(index) <= 63 ? m_flags0d8[index] : 0; }
    int GetValue(int index) { return static_cast<unsigned int>(index) <= 127 ? m_values1d8[index] : 0; }
    int IsShenronStyle() { return m_stylea00 != nullptr && m_stylea00->GetType() == 6; }
    const CommandShenron* GetShenron() const { return m_shenrona18; }
    int GetErodeState() { return m_shenrona18 != nullptr ? m_shenrona18->GetErodeState() : -1; }

    unsigned char m_unknown000[0xac];
    int m_partnerac;
    unsigned char m_unknown0b0[0xc8 - 0xb0];
    unsigned __int64 m_flagsc8;
    unsigned char m_unknown0d0[0xd8 - 0xd0];
    int m_flags0d8[64];
    int m_values1d8[128];
    unsigned char m_unknown3d8[0x908 - 0x3d8];
    AreaChange* m_areaChange908;
    unsigned char m_unknown910[0x918 - 0x910];
    CommandObjects* m_objects918;
    unsigned char m_unknown920[0x930 - 0x920];
    CommandFlow* m_flow930;
    CommandGiants* m_giants938;
    CommandTalk* m_talk940;
    unsigned char m_unknown948[0x960 - 0x948];
    CommandCasts* m_casts960;
    unsigned char m_unknown968[0xa00 - 0x968];
    QuestStyleInterface* m_stylea00;
    unsigned char m_unknowna08[0xa18 - 0xa08];
    CommandShenron* m_shenrona18;
};
extern CommandQuest* g_1415681b8;

struct CommandStatsEntry {
    int m_value00;
    int m_defeats04;
};
struct CommandStats {
    CommandStatsEntry* GetEntry(int player);  // 0x1407f9d20
};
extern CommandStats* g_14157f958;

// An entry of the two lists of the results that condition 36 looks through.
struct CommandResultEntry {
    int m_type00;
    int m_id04;
    int m_count08;
    int m_unknown0c;
    int m_unknown10;
};
struct CommandResult {
    unsigned char m_unknown00[0xd0];
    std::vector<CommandResultEntry> m_first0d0;
    std::vector<CommandResultEntry> m_second0e8;
};
CommandResult* sub_14023fcd0();  // reaches the save data: not read

// Declared only.
void ScriptLog(QuestScript* script, int level, const char* format, ...);  // 0x1407efef0, empty in this version
unsigned int GetRandom(EventCommandWork* work, int index);                // 0x1407e94d0
int IsDialogOnline();                                                     // 0x140819690. GUESS
void sub_1407efff0(QuestScript* script, int value);                       // reaches the save data: not read
int IsTransformed(int chara, int form);                                   // 0x140816d60
EventCast* FindTeamCast(CommandMob* mob);                                 // 0x1408147f0
EventCast* GetPartner();                                                  // 0x140814720
int IsPartnerQuest();                                                     // 0x140817080
int IsPartner(int chara);                                                 // 0x1404c1840
int IsErodeQuest();                                                       // 0x140818c30
int IsRaidQuest();                                                        // 0x140818ca0
int IsGiant(int cast);                                                    // 0x140818a20
void HideMessage(Battle::HudCockpit* hud, int message);                   // 0x1401b4240
int GetHudResult(Battle::HudCockpit* hud);                                // 0x1401b50d0
int TestCastNumbers(QuestScript* script, EventContext* context);          // 0x1407f4af0
int TestCondition28(QuestScript* script, EventContext* context);          // 0x1407f5340
int TestCastOnScreen(QuestScript* script, EventContext* context);         // 0x1407f5090
int TestCastStatus(QuestScript* script, EventContext* context);           // 0x1407f4c50
int TestStatsNumbers(QuestScript* script, EventContext* context);         // 0x1407f4770

extern const int g_141110230[3];  // the types that condition 65 can ask for

// `below` as in the comment of the conditions.
template <typename T>
inline int Compare(int below, T value, const T& limit) {
    if (below == 0) {
        if (value >= limit) {
            return 1;
        }
    } else if (value <= limit) {
        return 1;
    }
    return 0;
}

inline CommandMob* GetMob(EventCast* cast) { return reinterpret_cast<CommandMob*>(cast->vf37()); }
inline float GetLifePercent(const EventCast* cast) { return cast->m_life308 / cast->m_lifeMax314 * 100.0f; }

// Whether a character is of this kind: `own` 0 one of the quest's list, 1 one
// without an entry there; a race of 6 and a sex of 2 stand for any.
inline int IsKind(EventCast* cast, int own, int race, int sex) {
    CommandMob* mob = GetMob(cast);
    if (mob == nullptr) {
        return 0;
    }
    int is_race = 0;
    int is_sex = 0;
    int is_own;
    switch (own) {
    case 0:
        is_own = cast->m_spec40.GetQuestCharaId() >= 0;
        break;
    case 1:
        is_own = cast->m_spec40.GetQuestCharaId() < 0;
        break;
    default:
        is_own = 1;
        break;
    }
    int mob_race = mob->m_body4d8->GetRace();
    if (race >= 6 || mob_race == race) {
        is_race = 1;
    }
    int mob_sex = mob->GetBcs()->m_sex2d;
    if (sex >= 2 || mob_sex == sex) {
        is_sex = 1;
    }
    return is_own && is_race && is_sex;
}

int TestQuestCondition(QuestScript* script, EventContext* context) {
    int result = 0;
    switch (context->m_type) {
    case kCondNever:
        break;

    case kCondAlways1:
    case kCondAlways29:
    case kCondAlways31:
    case kCondAlways39:
        result = 1;
        break;

    case kCondMobsOut: {
        const QuestArg* args = GetArgs(script, context);
        CommandQuest* quest = g_1415681b8;
        int all = 1;
        unsigned int count = quest->GetMobCount();
        for (unsigned int i = 0; i < count; i++) {
            EventCast* cast = quest->GetMob(i);
            if (cast != nullptr && (args[0].i == -1 || cast->GetCharaCode() == args[0].i) && !cast->IsActionDone()) {
                all = 0;
                break;
            }
        }
        result = all;
        break;
    }

    case kCondCastArrived: {
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = g_1415681b8->GetCast(args[0].i);
        if (cast != nullptr && cast->IsAttachReady()) {
            result = args[1].i == 1 ? cast->m_flags2f8.b7 : 1;
        }
        break;
    }

    case kCondEventTime: {
        const QuestArg* args = GetArgs(script, context);
        float* time = reinterpret_cast<float*>(context->m_eventWork);
        if (time != nullptr) {
            *time += Common::GetFrameDelta();
            result = *time >= args[0].f;
        }
        break;
    }

    case kCondDemoReady:
        if (Demo::g_1415681e0->IsReady()) {
            AreaChange* change = g_1415681b8->m_areaChange908;
            if (change != nullptr) {
                change->SetLoadWait(0, 10);
            }
            result = 1;
        }
        break;

    case kCondDemoFinished:
        result = Demo::g_1415681e0->IsFinished() != 0;
        break;

    case kCondFade: {
        CommandBattle* battle = g_1415681c0;
        Common::ScrFade* fade = Common::g_141568230;
        switch (GetArgs(script, context)[0].i) {
        case 0:
            if (fade->IsFadeOutFinished() || fade->GetMode() != 1) {
                fade->SetSubScene(0x2b);
                result = 1;
            }
            break;
        case 1:
            if (fade->IsFadeInFinished()) {
                if (battle->m_hud4a58 != nullptr) {
                    battle->m_hud4a58->SetFlags23a44(1, 0);
                }
                fade->SetSubScene(0x2b);
                result = 1;
            }
            break;
        }
        break;
    }

    case kCondBattleTime: {
        const QuestArg* args = GetArgs(script, context);
        result = Compare(args[0].i, g_1415681c0->m_time58.GetElapsed(), args[1].f);
        break;
    }

    case kCondCastLife: {
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = g_1415681b8->GetCast(args[1].i);
        if (cast != nullptr) {
            float life = cast->m_life308;
            int percent = static_cast<int>(life / cast->m_lifeMax314 * 100.0f);
            int limit = static_cast<int>(args[2].f);
            if (args[0].i == 0) {
                if (percent >= limit) {
                    ScriptLog(script, 0, "%s,%s,-ckLife%f-life%f", "OVER", cast->m_spec40.GetCode(), args[2].f, life);
                    result = 1;
                }
            } else if (percent <= limit) {
                ScriptLog(script, 0, "%s,%s,-ckLife%f-life%f", "DOWNER", cast->m_spec40.GetCode(), args[2].f, life);
                result = 1;
            }
        }
        break;
    }

    case kCondHelper10:
    case kCondHelper13:
        result = TestCastNumbers(script, context);
        break;

    case kCondCastIsChara: {
        const QuestArg* args = GetArgs(script, context);
        CommandQuest* quest = g_1415681b8;
        int index = args[0].i;
        if (index == 0) {
            index = quest->GetHostIndex();
        }
        EventCast* cast = quest->GetCast(index);
        if (cast != nullptr && (cast->m_flagWord2f8 & 0x2000) && cast->GetCharaCode() == args[1].i &&
            QmlIdToEventCast(index) != nullptr) {
            switch (args[2].i) {
            case 0:
                result = 1;
                break;
            case 1:
                if (!quest->IsDemoRunning()) {
                    result = 1;
                }
                break;
            }
        }
        break;
    }

    case kCondChance: {
        int percent = GetArgs(script, context)[0].i;
        unsigned int number = context->m_work != nullptr ? GetRandom(context->m_work, 0) : 0;
        result = static_cast<int>(number % 100) < percent;
        break;
    }

    case kCondEnemiesOut: {
        const QuestArg* args = GetArgs(script, context);
        CommandQuest* quest = g_1415681b8;
        int out = 0;
        for (int i = 0; i < quest->GetCastCount(); i++) {
            EventCast* cast = quest->GetCast(i);
            if (cast != nullptr && cast->m_kind2dc == 2 && cast->IsActionDone()) {
                out++;
            }
        }
        result = out >= args[0].i;
        break;
    }

    case kCondOtherEventRan:
        result = script->m_runtime48->IsOtherEventRun(context->m_state, context->m_event) != 0;
        break;

    case kCondOwnLife: {
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = g_1415681b8->GetHost();
        if (cast != nullptr) {
            result = Compare(args[0].i, GetLifePercent(cast), args[1].f);
        }
        break;
    }

    case kCondTeamLife: {
        const QuestArg* args = GetArgs(script, context);
        CommandQuest* quest = g_1415681b8;
        float life = 0.0f;
        float life_max = 0.0f;
        for (int i = 0; i < quest->GetCastCount(); i++) {
            EventCast* cast = quest->GetCast(i);
            if (cast == nullptr || !(cast->m_flagWord2f8 & 0x20)) {
                continue;
            }
            switch (args[1].i) {
            case 1:
                if (!cast->IsLeaving()) {
                    continue;
                }
                break;
            case 2:
                if (cast->m_kind2dc != 1) {
                    continue;
                }
                break;
            case 3:
                if (cast->m_kind2dc != 2) {
                    continue;
                }
                break;
            default:
                xv2p_DprintfPatched2("TeamType None!");
                break;
            }
            life += cast->m_life308;
            life_max += cast->m_lifeMax314;
        }
        result = Compare(args[0].i, life / life_max * 100.0f, args[2].f);
        break;
    }

    case kCondCastDefeats: {
        const QuestArg* args = GetArgs(script, context);
        int defeats = 0;
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast != nullptr) {
            CommandStats* stats = g_14157f958;
            if (stats != nullptr) {
                defeats = stats->GetEntry(cast->GetPlayerIndex())->m_defeats04;
            }
        }
        result = defeats >= args[1].i;
        break;
    }

    case kCondDialogClosed:
        if (IsDialogOnline()) {
            CommandQuest* quest = g_1415681b8;
            result = quest != nullptr && quest->HasState(13) ? !quest->HasState(25) : 0;
            break;
        }
        if (script->m_dialog50 != 0 && !g_1415681b8->HasState(31)) {
            sub_1407efff0(script, script->m_dialog54);
            script->m_dialog50 = 0;
        }
        if (script->m_menu28 != nullptr) {
            script->m_menu28->vf09(Common::GetFrameDelta());
            if (!script->m_menu28->IsSuspended()) {
                for (int i = 0; i < GetPlayerCount(); i++) {
                    CommandMob* mob = g_1415681c0->GetPlayer(i);
                    if (mob != nullptr) {
                        mob->SetControl(0);
                    }
                }
            } else {
                script->m_menu28->vf12();
                if (script->m_menu28 != nullptr) {
                    delete script->m_menu28;
                    script->m_menu28 = nullptr;
                }
                result = 1;
            }
        }
        break;

    case kCondFlag: {
        const QuestArg* args = GetArgs(script, context);
        int on = args[1].i;
        if (g_1415681b8->GetFlag(args[0].i) == (on != 0)) {
            ScriptLog(script, 0, "%d,%s", args[0].i, on ? "TRUE" : "FALSE");
            result = 1;
        }
        break;
    }

    case kCondLocalRaceSex: {
        const QuestArg* args = GetArgs(script, context);
        int is_race = 0;
        int is_sex = 0;
        CommandMob* mob = g_1415681c0->GetLocalPlayer();
        if (mob != nullptr) {
            int race = mob->m_body4d8->GetRace();
            if (args[0].i >= 6 || race == args[0].i) {
                is_race = 1;
            }
            int sex = mob->GetBcs()->m_sex2d;
            if (args[1].i >= 2 || sex == args[1].i) {
                is_sex = 1;
            }
            result = is_race && is_sex;
        }
        break;
    }

    case kCondOnlineCount: {
        const QuestArg* args = GetArgs(script, context);
        result = Compare(args[0].i, g_1415681b8->m_flow930->GetCount(), args[1].i);
        break;
    }

    case kCondCharaCount: {
        const QuestArg* args = GetArgs(script, context);
        CommandQuest* quest = g_1415681b8;
        int count = 0;
        for (int i = 0; i < quest->GetCastCount(); i++) {
            EventCast* cast = quest->GetCast(i);
            if (cast != nullptr && !cast->IsActionDone() && cast->GetCharaCode() == args[0].i &&
                (cast->m_flagWord2f8 & 4) && (args[1].i == 0 || cast->m_kind2dc == args[1].i)) {
                count++;
            }
        }
        result = count == args[2].i;
        break;
    }

    case kCondCastSkillRunning: {
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = g_1415681b8->GetCast(args[0].i);
        if (cast == nullptr) {
            break;
        }
        int type = args[1].i;
        int index = args[2].i;
        CommandMob* mob = GetMob(cast);
        if (mob == nullptr) {
            break;
        }
        int is_running = 0;
        switch (type) {
        case 0:
        case 1:
        case 2:
        case 3:
            is_running = mob->GetSkillType() == type && mob->GetRunningSkillIndex() == index;
            break;
        case 4:
            if (cast->m_spec40.GetQuestCharaId() >= 0 && (mob->m_flagsb0 & 0x10)) {
                is_running = IsTransformed(cast->m_spec40.GetChara(), mob->GetFormKind());
            }
            break;
        }
        if (is_running) {
            ScriptLog(script, 0, "%s,type%d,id%d", cast->m_spec40.GetCode(), args[1].i, args[2].i);
            result = 1;
        }
        break;
    }

    case kCondCastSkillUsed: {
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = g_1415681b8->GetCast(args[0].i);
        if (cast != nullptr) {
            int type = args[1].i;
            int skill = Common::GetFirstSkillId(type) + args[2].i;
            if (cast->m_value414 == type && cast->m_value418 == skill) {
                cast->m_value414 = -1;
                cast->m_value418 = -1;
                ScriptLog(script, 0, "%s,type%d,id%d", cast->m_spec40.GetCode(), args[1].i, args[2].i + args[1].i);
                result = 1;
            }
        }
        break;
    }

    case kCondCastUseSkill: {
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast != nullptr) {
            cast->Set40c(args[1].i, Common::GetFirstSkillId(args[1].i) + args[2].i);
            cast->vf30(1, cast->m_value370);
            if (cast->IsActionDone()) {
                cast->Set40c(-1, -1);
                cast->vf30(0, 0.0f);
                result = 1;
            }
        }
        break;
    }

    case kCondTalkFinished: {
        const QuestArg* args = GetArgs(script, context);
        CommandTalk* talk = g_1415681b8->m_talk940;
        if (talk != nullptr && talk->IsFinished(args[0].i)) {
            result = 1;
        }
        break;
    }

    case kCondHelper28:
        result = TestCondition28(script, context);
        break;

    case kCondPlayerTargets: {
        CommandBattle* battle = g_1415681c0;
        int cast = GetArgs(script, context)[0].i;
        for (int i = 0; i < GetPlayerCount(); i++) {
            CommandMob* mob = battle->GetPlayer(i);
            if (mob != nullptr) {
                CommandMob* target = mob->GetTarget();
                if (target != nullptr && target->m_cast2300 == cast) {
                    result = 1;
                    break;
                }
            }
        }
        break;
    }

    case kCondCastPresent: {
        EventCast* cast = QmlIdToEventCast(GetArgs(script, context)[0].i);
        if (cast != nullptr && !cast->IsActionDone()) {
            ScriptLog(script, 0, "%s", cast->m_spec40.GetCode());
            result = 1;
        }
        break;
    }

    case kCondCastDown: {
        EventCast* cast = QmlIdToEventCast(GetArgs(script, context)[0].i);
        if (cast != nullptr && cast->vf66()) {
            ScriptLog(script, 0, "%s", cast->m_spec40.GetCode());
            result = 1;
        }
        break;
    }

    case kCondNoticeClosed: {
        EventVars* vars = context->m_vars;
        if (vars == nullptr) {
            result = 1;
            break;
        }
        CommandBattle* battle = g_1415681c0;
        if (battle->m_state4a80 != nullptr && battle->m_state4a80->m_value34 != 1) {
            if (battle->m_hud4a58 != nullptr) {
                HideMessage(battle->m_hud4a58, vars->m_unk160);
                vars->m_unk160 = 0;
            }
            g_1415681b8->SetFlag(0x8000, 0);
            result = 1;
        }
        break;
    }

    case kCondCastTargetsPlayer: {
        EventCast* cast = QmlIdToEventCast(GetArgs(script, context)[0].i);
        if (cast != nullptr) {
            CommandMob* mob = GetMob(cast);
            if (mob != nullptr) {
                CommandMob* target = mob->GetTarget();
                if (target != nullptr) {
                    EventCast* member = FindTeamCast(target);
                    if (member != nullptr && member->IsLeaving()) {
                        member->GetPlayerIndex();
                        result = 1;
                    }
                }
            }
        }
        break;
    }

    case kCondResultCount: {
        const QuestArg* args = GetArgs(script, context);
        CommandResult* data = sub_14023fcd0();
        int sum = 0;
        int type = args[0].i;
        int id = args[1].i;
        int count = args[2].i;
        for (std::vector<CommandResultEntry>::iterator it = data->m_first0d0.begin(); it != data->m_first0d0.end();
             ++it) {
            if (it->m_type00 == type && it->m_id04 == id && it->m_count08 >= count) {
                return 1;
            }
            if (type < 0 && id < 0) {
                sum += it->m_count08;
                if (sum >= count) {
                    return 1;
                }
            }
        }
        for (std::vector<CommandResultEntry>::iterator it = data->m_second0e8.begin(); it != data->m_second0e8.end();
             ++it) {
            if (it->m_type00 == type && it->m_id04 == id && it->m_count08 >= count) {
                return 1;
            }
            if (type < 0 && id < 0) {
                sum += it->m_count08;
                if (sum >= count) {
                    return 1;
                }
            }
        }
        break;
    }

    case kCondCastHasBall: {
        int id = GetArgs(script, context)[0].i;
        CommandBalls* balls = g_1415681c0->m_balls4a70;
        if (balls != nullptr) {
            for (unsigned int i = 0; i < 7; i++) {
                CommandBall* ball = balls->Get(i);
                if (ball != nullptr) {
                    EventCast* cast = QmlIdToEventCast(id);
                    if (cast != nullptr && cast->vf75() && ball->m_holder08 == cast->GetTeam()) {
                        result = 1;
                        break;
                    }
                }
            }
        }
        break;
    }

    case kCondObjectCount: {
        int count = GetArgs(script, context)[0].i;
        CommandObjects* objects = g_1415681b8->m_objects918;
        if (objects != nullptr && objects->GetCount() >= count) {
            result = 1;
        }
        break;
    }

    case kCondFilesReady: {
        CommandBattleState* state = g_1415681c0->m_state4a80;
        if (state != nullptr && state->AreFilesReady()) {
            result = 1;
        }
        break;
    }

    case kCondTalkChoice: {
        int id = GetArgs(script, context)[0].i;
        CommandTalk* talk = g_1415681b8->m_talk940;
        if (talk != nullptr) {
            result = talk->IsChoiceMade(id) != 0;
        }
        break;
    }

    case kCondTimer: {
        const QuestArg* args = GetArgs(script, context);
        CommandQuest* quest = g_1415681b8;
        if (quest != nullptr && quest->Test42(args[0].i, args[1].i, args[2].i)) {
            result = 1;
        }
        break;
    }

    case kCondNearNpc: {
        const QuestArg* args = GetArgs(script, context);
        CommandQuest* quest = g_1415681b8;
        if (quest->IsLeader()) {
            result = quest->FindNear(args[0].i) != nullptr;
        }
        break;
    }

    case 44:  // left out: save data
    case 45:  // left out: save data
        break;

    case kCondDemoFrame: {
        const QuestArg* args = GetArgs(script, context);
        Demo::MainSystem* demo = Demo::g_1415681e0;
        if (demo->m_active08) {
            Demo::Player* player = demo->m_player18;
            Demo::CutsceneFile* file = player != nullptr ? player->GetFile() : nullptr;
            float frame = file->m_time14;
            float rounded = static_cast<float>(static_cast<int>(frame >= 0.0f ? frame + 0.5f : frame - 0.49999994f));
            result = static_cast<int>(rounded) >= args[0].i;
        }
        break;
    }

    case kCondBallHolder: {
        const QuestArg* args = GetArgs(script, context);
        CommandBattle* battle = g_1415681c0;
        CommandBalls* balls = battle->m_balls4a70;
        if (balls == nullptr) {
            break;
        }
        for (unsigned int i = 0; i < 7; i++) {
            CommandBall* ball = balls->Get(i);
            if (ball == nullptr) {
                continue;
            }
            for (int player = 0; player < GetPlayerCount(); player++) {
                CommandMob* mob = battle->GetPlayer(player);
                if (mob == nullptr || ball->m_holder08 != mob->m_index44) {
                    continue;
                }
                int is_same = 0;
                CommandMob* local = battle->GetLocalPlayer();
                if (local != nullptr && battle->IsSameSide(local->m_index44, mob->m_index44)) {
                    is_same = 1;
                }
                switch (args[0].i) {
                case 0:
                    return 1;
                case 1:
                case 2:
                    if (is_same) {
                        return 1;
                    }
                    break;
                case 3:
                    if (!is_same) {
                        return 1;
                    }
                    break;
                }
            }
        }
        break;
    }

    case kCondTimeLeft: {
        const QuestArg* args = GetArgs(script, context);
        CommandBattle* battle = g_1415681c0;
        float elapsed = battle->m_time58.GetElapsed();
        result = Compare(args[0].i, battle->m_time58.GetLimit() - elapsed, args[1].f);
        break;
    }

    case kCondCastRevived: {
        const QuestArg* args = GetArgs(script, context);
        if (args == nullptr) {
            result = 1;
            break;
        }
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast == nullptr) {
            xv2p_DprintfPatched2("Event ReviveCheck TargetChara Invalid [%d]", args[0].i);
            result = 1;
        } else {
            result = cast->m_state354 == 7;
        }
        break;
    }

    case kCondHelper50:
        result = TestCastOnScreen(script, context);
        break;

    case kCondHud34Done: {
        Battle::HudCockpit* hud = g_1415681c0->m_hud4a58;
        if (hud != nullptr) {
            result = reinterpret_cast<Battle::HudSub_34*>(reinterpret_cast<char*>(hud) + 0x21c60)->IsDone();
        }
        break;
    }

    case kCondBattlePhase: {
        int phase = GetArgs(script, context)[0].i;
        CommandBattle* battle = g_1415681c0;
        if (battle != nullptr && battle->m_state4a80 != nullptr && battle->m_state4a80->GetPhase() == phase) {
            result = 1;
        }
        break;
    }

    case kCondPlayerInput: {
        const QuestArg* args = GetArgs(script, context);
        int first = args[0].i;
        int second = args[1].i;
        int third = args[2].i;
        CommandInput* input = g_1415681c0->m_input3bb0;
        input->GetKind(args[3].i);
        result = input->Test(first, second, third);
        break;
    }

    case kCondHudResult: {
        int answer = GetArgs(script, context)[0].i;
        Battle::HudCockpit* hud = g_1415681c0->m_hud4a58;
        result = GetHudResult(hud) == answer;
        if (result) {
            hud->ClearValue23a48();
        }
        break;
    }

    case kCondCastStatus:
        result = TestCastStatus(script, context);
        break;

    case kCondVoiceFinished: {
        int line = GetArgs(script, context)[0].i;
        CommandQuest* quest = g_1415681b8;
        if (quest != nullptr && quest->m_talk940 != nullptr && quest->m_talk940->IsVoiceFinished(line)) {
            result = 1;
        }
        break;
    }

    case kCondCastDamage: {
        const QuestArg* args = GetArgs(script, context);
        int id = args[0].i;
        int points = args[1].i;
        CommandQuest* quest = g_1415681b8;
        if (quest == nullptr) {
            break;
        }
        EventCast* cast = QmlIdToEventCast(id);
        if (cast == nullptr) {
            break;
        }
        float life_max = cast->m_lifeMax314;
        if (IsErodeQuest() && quest->m_giants938 != nullptr) {
            CommandGiant* giant = quest->m_giants938->GetErode();
            if (giant != nullptr && IsGiant(id)) {
                life_max = giant->m_life2c;
            }
        }
        if (IsRaidQuest() && quest->m_giants938 != nullptr) {
            CommandGiant* giant = quest->m_giants938->GetRaid();
            if (giant != nullptr && IsGiant(id)) {
                float ratio = cast->m_lifeMax314 / giant->m_ownLife28;
                ratio = ratio >= 0.0f ? (ratio < 1.0f ? ratio : 1.0f) : 0.0f;
                life_max = ratio * giant->m_life2c;
            }
        }
        if (static_cast<int>(life_max - cast->m_life308) >= points) {
            result = 1;
        }
        break;
    }

    case kCondFlag23Clear:
        if (g_1415681b8 == nullptr || !g_1415681b8->HasState(23)) {
            result = 1;
        }
        break;

    case kCondPartner: {
        int chara = GetArgs(script, context)[0].i;
        if (!IsPartnerQuest()) {
            xv2p_DprintfPatched2("Warning! Partner NotUseCategory!");
            result = 1;
            break;
        }
        CommandQuest* quest = g_1415681b8;
        if (quest != nullptr && IsPartner(chara)) {
            // 0x2d is another entry of the same partner. GUESS
            int partner = quest->m_partnerac == 0x2d ? 0x11 : quest->m_partnerac;
            if (partner == chara) {
                result = 1;
            }
        }
        break;
    }

    case kCondOwnKind:
        if (g_1415681c0 != nullptr && g_1415681b8 != nullptr) {
            const QuestArg* args = GetArgs(script, context);
            int own = args[0].i;
            int race = args[1].i;
            int sex = args[2].i;
            EventCast* cast = GetPartner();
            if (cast != nullptr) {
                result = IsKind(cast, own, race, sex);
            }
        }
        break;

    case 61:  // left out: save data
        break;

    case kCondCastKind:
        if (g_1415681c0 != nullptr && g_1415681b8 != nullptr) {
            const QuestArg* args = GetArgs(script, context);
            int own = args[1].i;
            int race = args[2].i;
            int sex = args[3].i;
            EventCast* cast = QmlIdToEventCast(args[0].i);
            if (cast != nullptr) {
                result = IsKind(cast, own, race, sex);
            }
        }
        break;

    case kCondGbbValue: {
        const QuestArg* args = GetArgs(script, context);
        if (args == nullptr) {
            break;
        }
        CommandBattle* battle = g_1415681c0;
        if (battle->IsGbb()) {
            CommandCrystals* crystals = &battle->m_crystalsd5e0;
            if (crystals != nullptr && args[0].i != 0) {
                int value = crystals->GetValue(args[0].i);
                result = Compare(args[1].i, value, static_cast<int>(args[2].f));
            }
        }
        break;
    }

    case kCondCastBit1: {
        const QuestArg* args = GetArgs(script, context);
        if (args != nullptr) {
            EventCast* cast = g_1415681b8->GetCast(args[0].i);
            if (cast != nullptr) {
                int on = cast->m_flags2f8.b1;
                result = args[1].i == 0 ? !on : on;
            }
        }
        break;
    }

    case kCondListEntry: {
        const QuestArg* args = GetArgs(script, context);
        if (args == nullptr) {
            break;
        }
        int type = 6;
        if (static_cast<unsigned int>(args[0].i) <= 2) {
            type = g_141110230[args[0].i];
        }
        CommandLists* lists = g_1415681b8->GetLists();
        if (lists == nullptr) {
            break;
        }
        std::vector<CommandPair>* list = args[1].i != 0 ? &lists->m_second20 : &lists->m_first08;
        if (list != nullptr) {
            for (std::vector<CommandPair>::iterator it = list->begin(); it != list->end(); ++it) {
                if (it->m_type00 == type && it->m_number04 == args[2].i + 1) {
                    return 1;
                }
            }
        }
        break;
    }

    case kCondSideState: {
        const QuestArg* args = GetArgs(script, context);
        if (args != nullptr) {
            int value = args[0].i == 0;
            CommandLists* lists = g_1415681b8->GetLists();
            if (lists != nullptr && lists->m_kind00 == 2) {
                result = lists->m_value04 == value;
            }
        }
        break;
    }

    case kCondValue: {
        const QuestArg* args = GetArgs(script, context);
        result = g_1415681b8->GetValue(args[0].i) == args[1].i;
        break;
    }

    case kCondShenronPhase: {
        const QuestArg* args = GetArgs(script, context);
        if (args != nullptr) {
            const CommandShenron* style = g_1415681b8->GetShenron();
            result = args[0].i == (style != nullptr ? style->m_mode10 : -1);
        }
        break;
    }

    case kCondErodeState: {
        const QuestArg* args = GetArgs(script, context);
        CommandQuest* quest = g_1415681b8;
        if (args != nullptr && quest != nullptr && quest->IsShenronStyle()) {
            switch (args[0].i) {
            case 0:
                if (quest->GetErodeState() >= args[1].i) {
                    result = 1;
                }
                break;
            case 1:
                if (quest->GetErodeState() <= args[1].i) {
                    result = 1;
                }
                break;
            }
        }
        break;
    }

    case kCondAsyncDone: {
        CommandAsync* async = g_1415681b8->GetAsync();
        if (!async->m_isWaiting30) {
            CommandLock lock(*async);
            async->m_isWaiting30 = true;
        }
        if (async->m_isDone31) {
            async->m_isWaiting30 = false;
            async->m_isDone31 = false;
            result = 1;
        }
        break;
    }

    case kCondShenronStep: {
        const QuestArg* args = GetArgs(script, context);
        if (args != nullptr) {
            const CommandShenron* style = g_1415681b8->GetShenron();
            result = args[0].i == (style != nullptr ? style->m_count14 : -1);
        }
        break;
    }

    case kCondBattleValue24: {
        const QuestArg* args = GetArgs(script, context);
        CommandBattle* battle = g_1415681c0;
        if (args != nullptr && battle != nullptr && battle->m_state4a80 != nullptr &&
            battle->m_state4a80->m_value24 == args[0].i) {
            result = 1;
        }
        break;
    }

    case kCondHelper72:
        result = TestStatsNumbers(script, context);
        break;
    }
    return result;
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
