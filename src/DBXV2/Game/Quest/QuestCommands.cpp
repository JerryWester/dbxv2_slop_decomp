// The conditions and actions of the quest scripts: two functions with one
// switch each. The runner (EventTable) asks for the conditions of an event
// and, when all of them hold, runs its actions in order.
//
// Both functions are partial on purpose: the cases marked "left out" were not
// read and are not part of this project.
#include "Game/Quest/QuestCommands.h"

#include "Game/Quest/QuestCommandViews.h"
#include "Game/Battle/CameraManager.h"
#include "Game/Battle/HudSub_34.h"
#include "Game/Battle/MobStateUtil.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Battle/TtlBtlHudHint.h"
#include "Game/Quest/EventDemo.h"
#include "Game/Quest/QuestBGM.h"
#include "Game/Sound/System.h"
#include "Game/Vfx/Manager.h"

namespace XG {
namespace Game {
namespace Quest {

extern const int g_14110fe80[4];  // sound banks with music: actions 128, 138 and 139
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
// EventCast calls it GetCharaCode, but action 58, the change of the stage,
// sets this number to the new stage.
inline int GetStage(EventCast* cast) { return cast->GetCharaCode(); }
// The parts are private in HudCockpit.
template <typename T>
inline T* GetHudPart(Battle::HudCockpit* hud, int offset) {
    return reinterpret_cast<T*>(reinterpret_cast<char*>(hud) + offset);
}
inline CommandTitle* GetTitle(Battle::HudCockpit* hud) {
    return GetHudPart<CommandTitle>(hud, 0x1b4a8);
}
inline float Clamp(float value, float low, float high) {
    value = value < low ? low : value;
    return value < high ? value : high;
}
inline float AtLeast(float value, float low) { return value > low ? value : low; }
inline float CountDown(EventCommandWork* work) {
    float time = work->GetTime();
    time -= Common::GetFrameDelta();
    work->SetTime(time);
    return time;
}
// For EventCast::ForEach.
void JoinCast(EventCast* cast) { cast->JoinAlly(); }
void LeaveCast(EventCast* cast) { cast->vf22(); }
void ResetCastMotion(EventCast* cast) { cast->ResetMotion(); }
void AppearCast(EventCast* cast) { cast->Appear(); }
// For EventCast::ForAll.
int HasCastFlags(EventCast* cast, int mask) { return (cast->m_flagWord2f8 & mask) == mask; }  // 0x14012ec90, folded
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

    case kCondStageOut: {
        const QuestArg* args = GetArgs(script, context);
        CommandQuest* quest = g_1415681b8;
        int all = 1;
        unsigned int count = quest->GetMobCount();
        for (unsigned int i = 0; i < count; i++) {
            EventCast* cast = quest->GetMob(i);
            if (cast != nullptr && (args[0].i == -1 || GetStage(cast) == args[0].i) && !cast->IsActionDone()) {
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

    case kCondCharaDefeats:
    case kCondCharaDefeats13:
        result = TestCharaDefeats(script, context);
        break;

    case kCondCastOnStage: {
        const QuestArg* args = GetArgs(script, context);
        CommandQuest* quest = g_1415681b8;
        int index = args[0].i;
        if (index == 0) {
            index = quest->GetHostIndex();
        }
        EventCast* cast = quest->GetCast(index);
        if (cast != nullptr && (cast->m_flagWord2f8 & 0x2000) && GetStage(cast) == args[1].i &&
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

    case kCondStageCount: {
        const QuestArg* args = GetArgs(script, context);
        CommandQuest* quest = g_1415681b8;
        int count = 0;
        for (int i = 0; i < quest->GetCastCount(); i++) {
            EventCast* cast = quest->GetCast(i);
            if (cast != nullptr && !cast->IsActionDone() && GetStage(cast) == args[0].i &&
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

    case kCondCastHitBySkill: {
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

    case kCondCastBeatenBySkill: {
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

    case kCondTeamDefeats:
        result = TestTeamDefeats(script, context);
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

    case kCondDemoClosed: {
        EventVars* vars = context->m_vars;
        if (vars == nullptr) {
            result = 1;
            break;
        }
        CommandBattle* battle = g_1415681c0;
        if (battle->m_state4a80 != nullptr && battle->m_state4a80->m_value34 != 1) {
            if (battle->m_hud4a58 != nullptr) {
                SetHudParts(battle->m_hud4a58, vars->m_unk160);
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

    case kCondPlayerPresent: {
        const QuestArg* args = GetArgs(script, context);
        CommandQuest* quest = g_1415681b8;
        if (quest->IsLeader()) {
            result = quest->GetFighter(args[0].i) != nullptr;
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

    case kCondCastOnScreen:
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

    case kCondCastsDefeats:
        result = TestCastsDefeats(script, context);
        break;
    }
    return result;
}

// The actions. Most of them are done at once; the others give 0 until they
// have ended, and the event waits for them.
int RunQuestAction(QuestScript* script, EventContext* context) {
    int result = 1;
    switch (context->m_type) {
    case 0:
    case 24:
    case 77:
    case 95:
    case 123:
        break;

    case kActSetB0:
        g_1415681b8->m_valueb0 = 1;
        break;

    case kActFadeIn:
        result = FadePicture(script, context, 1);
        break;

    case kActFadeOut:
        result = FadePicture(script, context, 0);
        break;

    case kActPlayBgm: {
        if (g_1415681b8->HasState(28)) {
            xv2p_DprintfPatched2("CustomBgm Enable. EventCancel!");
            break;
        }
        const QuestArg* args = GetArgs(script, context);
        EventCommandWork* work = context->m_work;
        if (work == nullptr) {
            break;
        }
        int bank = -1;
        switch (args[0].i) {
        case 0:
            bank = GetQuestBgmBank();
            break;
        case 1:
            bank = 2;
            break;
        }
        switch (work->GetState()) {
        case 0:
            if (args[0].i == 0) {
                Sound::StopBankType(1, 0);
            }
            if (bank >= 0) {
                Sound::CreateAndPlayCue(bank, args[1].i, 0, nullptr, nullptr, nullptr, nullptr, -1.0f, args[2].i, 0, 0);
            }
            work->SetTime(static_cast<float>(args[2].i) * 0.001f);
            work->SetState(4);
            result = 0;
            break;
        case 4:
            if (CountDown(work) > 0.0f) {
                result = 0;
            }
            break;
        }
        break;
    }

    case kActStopBgm: {
        if (g_1415681b8->HasState(28)) {
            xv2p_DprintfPatched2("CustomBgm Enable. EventCancel!");
            break;
        }
        if (sub_140818df0(5) && sub_140857960()) {
            break;
        }
        const QuestArg* args = GetArgs(script, context);
        EventCommandWork* work = context->m_work;
        if (work == nullptr || g_1415681b8 == nullptr) {
            break;
        }
        switch (work->GetState()) {
        case 0:
            switch (args[0].i) {
            case 0:
                Sound::StopBankType(1, args[2].i);
                break;
            case 1:
                Sound::StopCue(0x19a, args[2].i);
                break;
            }
            work->SetTime(static_cast<float>(args[2].i) * 0.001f);
            work->SetState(4);
            result = 0;
            break;
        case 4:
            if (CountDown(work) > 0.0f) {
                result = 0;
            }
            break;
        }
        break;
    }

    case kActLoadDemo:
        result = LoadDemo(script, context);
        break;

    case kActAddDemoActor: {
        EventWork* work = context->m_eventWork;
        if (context->m_vars != nullptr && work != nullptr) {
            if (static_cast<unsigned int>(work->m_unk20) < 7) {
                work->m_values04[work->m_unk20] = GetArgs(script, context)[0].i;
                work->m_unk20++;
            } else {
                xv2p_DprintfPatched2("ActorRegistMax! [Max:%d]", 7);
            }
        }
        break;
    }

    case kActStartDemo:
        result = StartDemo(script, context);
        break;

    case kActResetCast: {
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast != nullptr) {
            cast->SetState(1, 1);
            CommandMob* mob = GetMob(cast);
            if (mob != nullptr) {
                mob->ChangeState(1);
                mob->PlayAction(0);
            }
        }
        ScriptLog(script, 0, "%s.%d", GetCastCode(args[0].i), args[1].i);
        break;
    }

    case kActSetFace: {
        const QuestArg* args = GetArgs(script, context);
        int face = args[1].i;
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast != nullptr) {
            cast->m_value368 = face;
            cast->vf27(face);
        }
        ScriptLog(script, 0, "%s.%d", GetCastCode(args[0].i), args[1].i);
        break;
    }

    case kActRemoveCast:
    case kActRemoveCast16:
        result = RemoveCast(script, context);
        break;

    case kActMoveCast:
    case kActMoveCast17:
        result = MoveCastToPlace(script, context);
        break;

    case kActSetFighting:
    case kActSetFighting18:
        result = SetCastFighting(script, context);
        break;

    case kActHeal: {
        const QuestArg* args = GetArgs(script, context);
        float percent = args[1].f;
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast != nullptr) {
            cast->SetState(0, 1);
            float life_max = cast->m_lifeMax314;
            float life = percent * life_max * 0.01f + cast->m_life308;
            cast->m_life308 = life < life_max ? life : life_max;
            cast->vf42();
        }
        ScriptLog(script, 0, "%s:%f", GetCastCode(args[0].i), args[1].f);
        break;
    }

    case kActShowHud: {
        CommandBattle* battle = g_1415681c0;
        CommandQuest* quest = g_1415681b8;
        EventCast* host = quest->GetHost();
        if (host != nullptr && host->m_spec40.GetQuestCharaId() >= 0 && quest->m_talk940 != nullptr &&
            quest->m_talk940->GetCommonTalk() != nullptr) {
            quest->m_talk940->GetCommonTalk()->SayRandom(8, 1, 0);
        }
        if (battle->m_hud4a58 != nullptr) {
            SetHudParts(battle->m_hud4a58, 0x5f);
        }
        quest->SetFlag(0x20000, 0);
        break;
    }

    case kActAction21: {
        CommandQuest* quest = g_1415681b8;
        quest->sub_1408138a0();
        Battle::HudCockpit* hud = g_1415681c0->m_hud4a58;
        SetHudParts(hud, 0x5f);
        sub_1401b40d0(hud);
        CommandMob* subject = reinterpret_cast<CommandMob*>(Battle::CameraManager::GetInstancePtr()->GetSubject());
        if (subject != nullptr) {
            hud->ChangeValueB74(0, subject->m_index44);
        }
        quest->SetFlag(4, 0);
        quest->SetFlag(0x100, 1);
        CommandRefresher* refresher = sub_140064940();
        if (refresher != nullptr) {
            refresher->sub_140066310();
        }
        break;
    }

    case kActLetPlayersAct: {
        int can_act = GetArgs(script, context)[0].i == 1;
        CommandBattle* battle = g_1415681c0;
        for (int i = 0; i < GetPlayerCount(); i++) {
            EventCast* cast = FindTeamCast(battle->GetPlayer(i));
            if (cast != nullptr) {
                cast->vf29(can_act);
            }
        }
        break;
    }

    case kActChangeState:
    case kActChangeState69:
        RequestState(script, GetArgs(script, context)[0].i, context->m_index);
        break;

    case kActTrespass:
        result = AppearWithDemo(script, context, 1);
        break;

    case kActPlayCastDemo:
        result = PlayCastDemo(script, context);
        break;

    case kActShowResult: {
        int is_online = IsDialogOnline();
        CommandQuest* quest = g_1415681b8;
        const QuestArg* args = GetArgs(script, context);
        if (is_online) {
            int first = args[0].i;
            int is_direct = args[1].i;
            if (quest->HasState(13)) {
                xv2p_DprintfPatched2("TTLResult CallOverlap! Check to QED!");
                break;
            }
            quest->sub_140810eb0();
            if (is_direct == 1) {
                quest->sub_140810000();
            } else {
                quest->SetFlag(0x2000000, 1);
                quest->SetFlag(0x4000000, first != 1);
            }
            break;
        }
        int first = args[0].i == 1;
        if (args[1].i == 1) {
            if (quest->HasState(32)) {
                quest->SetFlag(0x800, 1);
            }
            quest->sub_140810000();
            break;
        }
        int value = 0;
        if (sub_140817650(&value) && value != 0) {
            quest->SetFlag(0x80000000, 1);
            script->m_dialog50 = 1;
            script->m_dialog54 = first;
            if (g_1415681c0 != nullptr && g_1415681c0->m_hud4a58 != nullptr) {
                g_1415681c0->m_hud4a58->SetFlags23a44(1, 0);
            }
        } else {
            sub_1407efff0(script, first);
        }
        break;
    }

    case kActShowTheme:
        result = ShowTheme(script, context);
        break;

    case kActSetSkin: {
        const QuestArg* args = GetArgs(script, context);
        int skin = args[1].i;
        EventCast* cast = g_1415681b8->GetCast(args[0].i);
        if (cast != nullptr) {
            cast->SetSkin(skin);
        }
        ScriptLog(script, 0, "%s,%d", GetCastCode(args[0].i), args[1].i);
        break;
    }

    case kActSetValue3e8: {
        const QuestArg* args = GetArgs(script, context);
        CommandQuest* quest = g_1415681b8;
        quest->SetFlag(2, 1);
        quest->m_value3e8 = args[0].i;
        break;
    }

    case kActShowTitle: {
        const QuestArg* args = GetArgs(script, context);
        CommandQuest* quest = g_1415681b8;
        EventCommandWork* work = context->m_work;
        if (work == nullptr) {
            break;
        }
        Battle::HudCockpit* hud = g_1415681c0->m_hud4a58;
        if (hud == nullptr) {
            break;
        }
        switch (work->GetState()) {
        case 0:
            switch (args[0].i) {
            case 0:
                GetTitle(hud)->Show(2);
                quest->SetFlag(0x10, 1);
                break;
            case 1:
                GetTitle(hud)->Show(3);
                quest->SetFlag(0x10, 1);
                quest->SetFlag(0x20, 1);
                break;
            case 2:
                GetTitle(hud)->Show(4);
                quest->SetFlag(0x800, 1);
                break;
            case 3:
                quest->SetFlag(0x100000000, 1);
                break;
            }
            work->SetTime(1.6f);
            work->SetState(7);
            result = 0;
            break;
        case 7:
            if (CountDown(work) > 0.0f) {
                result = 0;
                break;
            }
            switch (args[0].i) {
            case 0:
            case 1:
            case 2:
                GetTitle(hud)->Hide();
                break;
            }
            work->m_values[0] = 0;
            break;
        default:
            result = 0;
            break;
        }
        break;
    }

    case kActWaitPlayers: {
        EventCommandWork* work = context->m_work;
        if (work == nullptr || g_1415681c0->m_hud4a58 == nullptr) {
            break;
        }
        CommandTitle* title = GetTitle(g_1415681c0->m_hud4a58);
        switch (work->GetState()) {
        case 0:
            if (sub_14076b3f0()) {
                sub_14076ac50()->vf70(0, 2.0f);
            }
            work->SetState(7);
            result = 0;
            break;
        case 7:
            if (sub_14076b3f0() && !sub_14076ac50()->vf69(1)) {
                result = 0;
                break;
            }
            title->Start(3);
            work->SetState(8);
            result = 0;
            break;
        case 8:
            if (!title->IsRunning()) {
                work->SetState(10);
            }
            result = 0;
            break;
        case 10: {
            work->SetState(0);
            CommandQuest* quest = g_1415681b8;
            quest->SetFlag(0x400, 1);
            if (quest->m_bgm950 != nullptr) {
                quest->m_bgm950->SetFlag(1);
            }
            break;
        }
        default:
            result = 0;
            break;
        }
        break;
    }

    case kActSetClock: {
        const QuestArg* args = GetArgs(script, context);
        CommandQuest* quest = g_1415681b8;
        CommandBattleTime* time = &g_1415681c0->m_time58;
        if (time == nullptr) {
            break;
        }
        float elapsed = time->GetElapsed();
        float limit = time->GetLimit();
        switch (args[0].i) {
        case 0:
            elapsed -= args[1].f;
            time->SetElapsed(elapsed > 0.0f ? elapsed : 0.0f);
            break;
        case 1:
            elapsed += args[1].f;
            time->SetElapsed(limit > elapsed ? elapsed : limit);
            break;
        case 2:
            time->SetElapsed(args[1].f);
            break;
        }
        quest->SetFlag(8, 1);
        break;
    }

    case kActSetLeastLife: {
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = g_1415681b8->GetCast(args[1].i);
        if (cast != nullptr) {
            cast->vf30(args[0].i == 1, args[2].f);
            ScriptLog(script, 0, "%s,%s,%f", cast->m_spec40.GetCode(), args[0].i ? "TRUE" : "FALSE", args[2].f);
        }
        break;
    }

    case kActStopTalk:
        if (g_1415681b8->m_talk940 != nullptr) {
            g_1415681b8->m_talk940->Stop();
        }
        break;

    case kActSetStat:
        result = sub_1407f3040(script, context);
        break;

    case kActSetBit16: {
        const QuestArg* args = GetArgs(script, context);
        int on = args[1].i;
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast != nullptr) {
            if (on == 1) {
                cast->SetFlag16();
            } else {
                cast->ClearFlag16();
            }
            ScriptLog(script, 0, "%s,%s", GetCastCode(args[0].i), args[1].i ? "TRUE" : "FALSE");
        }
        break;
    }

    case kActSetGoal: {
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast == nullptr || !cast->IsSpawned()) {
            break;
        }
        int goal = 8;
        switch (args[1].i) {
        case 0:
            goal = 8;
            break;
        case 1:
            goal = 9;
            break;
        case 2:
            goal = 10;
            break;
        case 3:
            goal = 11;
            break;
        case 4:
            goal = 12;
            break;
        case 5:
            goal = 13;
            break;
        case 6:
            goal = 5;
            break;
        }
        cast->vf65(args[2].i == 1 ? goal : 0, -1, -1, -1.0f, -1.0f, -1.0f);
        CommandMob* mob = GetMob(cast);
        if (mob != nullptr && mob->m_ai11a0 != nullptr) {
            mob->m_ai11a0->SetGoal(goal, -1, -1, -1.0f, -1.0f, -1.0f);
        }
        ScriptLog(script, 0, "%s,%d", cast->m_spec40.GetCode(), goal);
        break;
    }

    case kActSetTarget: {
        const QuestArg* args = GetArgs(script, context);
        int id = args[1].i;
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast == nullptr) {
            break;
        }
        EventCast* target = QmlIdToEventCast(id);
        if (target == nullptr) {
            break;
        }
        CommandMob* mob = GetMob(cast);
        if (mob == nullptr) {
            break;
        }
        CommandMob* target_mob = GetMob(target);
        if (target_mob == nullptr || cast->IsActionDone()) {
            break;
        }
        CommandAI* ai = mob->m_ai11a0;
        if (ai != nullptr) {
            mob->m_targets1fd0.Clear();
            sub_140078380(mob, target_mob, 0);
            CommandAIRule rule(ai->m_rule20);
            rule.m_valuec0 = 0;
            rule.m_valuec4 = 0;
            rule.m_valuec6 = 0x78;
            ai->m_rule20 = rule;
            ai->m_value128 = args[2].i == 1;
            ScriptLog(script, 0, "%s,%d", cast->m_spec40.GetCode(), args[1].i);
        }
        break;
    }

    case kActSetActive: {
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = g_1415681b8->FindCast(args[0].i);
        if (cast != nullptr) {
            cast->ForEach(args[1].i == 1 ? JoinCast : LeaveCast);
            if (args[2].i == 1) {
                cast->ForEach(ResetCastMotion);
            }
            ScriptLog(script, 0, "%s,%s", cast->m_spec40.GetCode(), args[1].i ? "TRUE" : "FALSE");
        }
        break;
    }

    case kActTrespassTwo:
        result = AppearWithDemo(script, context, 2);
        break;

    case kActTrespassThree:
        result = AppearWithDemo(script, context, 3);
        break;

    case kActExitWithDemo:
        result = ExitWithDemo(script, context);
        break;

    case kActSetNpcTalk: {
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast == nullptr) {
            break;
        }
        CommandNpc* npc = reinterpret_cast<CommandCastNpc*>(cast)->GetNpc();
        if (npc != nullptr) {
            int value = args[1].i;
            npc->SetCastValue(value);
            if (value < 0) {
                cast->vf106();
                cast->m_flagWord2f8 &= ~0x40000000;
            } else {
                cast->vf105();
                cast->m_flagWord2f8 |= 0x40000000;
            }
            ScriptLog(script, 0, "%s,%d", cast->m_spec40.GetCode(), args[1].i);
        }
        break;
    }

    case kActHelper48: {
        const QuestArg* args = GetArgs(script, context);
        result = sub_1407f58e0(script, context, args[0].i, args[1].i, args[2].i, args[3].f, -1);
        break;
    }

    case kActPowerUp: {
        const QuestArg* args = GetArgs(script, context);
        result = PowerUpWithDemo(script, context, args[0].i, args[1].i, args[2].i, -1);
        break;
    }

    case kActMarkStage: {
        const QuestArg* args = GetArgs(script, context);
        if (args[1].i == 1) {
            g_1415681b8->sub_14080bb20(args[0].i);
        } else {
            g_1415681b8->sub_1408138c0(args[0].i);
        }
        ScriptLog(script, 0, "%d,%s", args[0].i, args[1].i ? "TRUE" : "FALSE");
        break;
    }

    case kActSendEvent6: {
        const QuestArg* args = GetArgs(script, context);
        int value = args[1].i;
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast != nullptr) {
            cast->SendAttach2Event6(value);
            ScriptLog(script, 0, "%s,%d", cast->m_spec40.GetCode(), args[1].i);
        }
        break;
    }

    case kActSwapCast: {
        const QuestArg* args = GetArgs(script, context);
        const char* name = reinterpret_cast<const char*>(args);
        CommandBattle* battle = g_1415681c0;
        CommandQuest* quest = g_1415681b8;
        if (battle != nullptr && quest != nullptr) {
            EventCast* cast = QmlIdToEventCast(args[6].i);
            if (cast != nullptr) {
                cast->SetName(name, 1);
                CommandMob* mob = GetMob(cast);
                if (mob != nullptr && mob == battle->GetLocalMob()) {
                    if (mob->m_targets1fd0.GetKind() == 2) {
                        mob->Func0D6F60();
                    }
                    cast->vf19(0, 1, 1);
                    if (quest->m_areaChange908 != nullptr) {
                        quest->m_areaChange908->IsInEnd();
                    }
                }
            }
        }
        ScriptLog(script, 0, "%s,%s", GetCastCode(args[6].i), name);
        break;
    }

    case kActSetMark: {
        const QuestArg* args = GetArgs(script, context);
        if (g_1415681b8->m_objects918 == nullptr) {
            break;
        }
        EventCast* cast = g_1415681b8->FindCast(args[0].i);
        if (cast != nullptr) {
            if (args[1].i == 1) {
                cast->vf105();
            } else {
                cast->vf106();
            }
        }
        break;
    }

    case kActChangeModel:
        result = ChangeModelWithDemo(script, context, 1);
        break;

    case kActAppear: {
        const QuestArg* args = GetArgs(script, context);
        EventCommandWork* work = context->m_work;
        if (work == nullptr) {
            break;
        }
        if (g_1415681b8->HasState(19)) {
            xv2p_DprintfPatched2("SetReplaceCharaLoad wait....");
            result = 0;
            break;
        }
        if (g_1415681b8->m_areaChange908 != nullptr && g_1415681b8->m_areaChange908->IsInEnd()) {
            result = 0;
            break;
        }
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast == nullptr) {
            break;
        }
        switch (work->GetState()) {
        case 0:
            cast->ForEach(AppearCast);
            work->SetState(7);
            // fall through
        case 7:
            if (cast->ForAll(HasCastFlags, 0x10)) {
                result = 0;
            }
            break;
        }
        break;
    }

    case kActClearBit12: {
        EventCast* cast = QmlIdToEventCast(GetArgs(script, context)[0].i);
        if (cast != nullptr) {
            cast->vf36(0);
            ScriptLog(script, 0, "%s", cast->m_spec40.GetCode());
        }
        break;
    }

    case kActWait: {
        const QuestArg* args = GetArgs(script, context);
        EventWork* work = context->m_eventWork;
        if (work != nullptr) {
            float& time = reinterpret_cast<float&>(work->m_unk00);
            time += Common::GetFrameDelta();
            result = time >= args[0].f;
        }
        break;
    }

    case kActPlayDemoOfCasts:
        result = PlayDemoOfCasts(script, context);
        break;

    case kActDamage: {
        const QuestArg* args = GetArgs(script, context);
        int id = args[0].i;
        if (!g_1415681b8->m_flow930->sub_1408064f0()) {
            break;
        }
        EventCast* cast = QmlIdToEventCast(id);
        if (cast != nullptr) {
            float percent = args[1].f;
            if (percent >= 100.0f) {
                percent = 101.0f;
            }
            float damage = percent * cast->m_lifeMax314 * 0.01f;
            cast->vf31(-1, 0, damage, 0, -1);
            ScriptLog(script, 0, "%s:%f", cast->m_spec40.GetCode(), damage);
        }
        break;
    }

    case kActSetRemark: {
        const QuestArg* args = GetArgs(script, context);
        if (g_1415681b8->m_talk940 == nullptr) {
            break;
        }
        CommandCommonTalk* talk = g_1415681b8->m_talk940->GetCommonTalk();
        if (talk == nullptr) {
            break;
        }
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast == nullptr) {
            break;
        }
        int line = GetRemarkLine(args[1].i);
        int value = args[2].i;
        int value2 = args[3].i;
        if (line >= 18) {
            for (int i = 0; i < 18; i++) {
                for (int player = 0; player < 14; player++) {
                    talk->Set(cast->m_spec40.GetChara(), cast->m_spec40.GetCostume(), player, i, value, value2);
                }
            }
        } else {
            for (int player = 0; player < 14; player++) {
                talk->Set(cast->m_spec40.GetChara(), cast->m_spec40.GetCostume(), player, line, value, value2);
            }
        }
        break;
    }

    case kActAllowSkill:
        result = AllowSkill(script, context);
        break;

    case kActSetSightDistance: {
        const QuestArg* args = GetArgs(script, context);
        int value = static_cast<int>(args[1].f);
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast != nullptr) {
            cast->m_value404 = value;
            ScriptLog(script, 0, "%s:%d", cast->m_spec40.GetCode(), static_cast<int>(args[1].f));
        }
        break;
    }

    case kActAddPair: {
        const QuestArg* args = GetArgs(script, context);
        CommandBattleState* state = g_1415681c0->m_state4a80;
        if (state != nullptr) {
            CommandPair pair;
            pair.m_type00 = args[0].i;
            pair.m_number04 = args[1].i;
            state->m_pairsa0[state->m_pairCount9c] = pair;
            state->m_pairCount9c++;
        }
        break;
    }

    case kActPlaceBall:
        result = PlaceDragonBall(script, context);
        break;

    case kActSetMobFlag4: {
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast == nullptr) {
            break;
        }
        CommandMob* mob = GetMob(cast);
        if (mob != nullptr) {
            if (args[1].i == 1) {
                mob->m_flags58 &= ~4;
                ScriptLog(script, 0, "%s", GetCharacterCode(mob->m_charabc));
            } else {
                mob->m_flags58 |= 4;
                ScriptLog(script, 0, "%s", GetCharacterCode(mob->m_charabc));
            }
        }
        break;
    }

    case kActSetText67: {
        const char* text = reinterpret_cast<const char*>(GetArgs(script, context));
        if (g_1415681c0->m_state4a80 != nullptr) {
            g_1415681c0->m_state4a80->sub_140182b70(text);
        }
        ScriptLog(script, 0, "%s", text);
        break;
    }

    case kActSetCollision: {
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast == nullptr) {
            break;
        }
        CommandMob* mob = GetMob(cast);
        if (mob != nullptr) {
            if (args[1].i == 1) {
                mob->m_flags78 |= 0x100;
            } else {
                mob->m_flags78 &= ~0x100;
            }
            const char* text = args[1].i == 1 ? "AtariOFF" : "AtariON";
            ScriptLog(script, 0, "%s:%s", GetCharacterCode(mob->m_charabc), text);
        }
        break;
    }

    case kActSkipTalkGroup: {
        const QuestArg* args = GetArgs(script, context);
        if (g_1415681b8->m_talk940 == nullptr) {
            break;
        }
        CommandGroupTalk* talk = g_1415681b8->m_talk940->GetGroupTalk();
        if (talk == nullptr) {
            break;
        }
        int casts[3] = {args[1].i, args[2].i, args[3].i};
        CommandSpeaker speakers[7];
        int i;
        for (i = 0; i < 3; i++) {
            EventCast* cast = QmlIdToEventCast(casts[i]);
            if (cast == nullptr || !(cast->m_flagWord2f8 & 0x20)) {
                return 1;
            }
            speakers[i].m_chara00 = cast->m_spec40.GetChara();
            speakers[i].m_costume04 = cast->m_spec40.GetCostume();
            speakers[i].m_value08 = -1;
        }
        int kind = args[0].i;
        if (kind >= 3) {
            talk->AddUsed(speakers, 0, CommandGroupTalk::kFlag_AnyFace | CommandGroupTalk::kFlag_AllKinds);
        } else {
            talk->AddUsed(speakers, kind, CommandGroupTalk::kFlag_AnyFace);
        }
        break;
    }

    case kActOpenTutorial:
        result = OpenTutorial(script, context);
        break;

    case kActGiveBall: {
        const QuestArg* args = GetArgs(script, context);
        int id = args[1].i;
        CommandObjects* objects = g_1415681b8->m_objects918;
        if (objects == nullptr) {
            break;
        }
        CommandObjectList* list = g_1415681b8->m_objectList920;
        if (list == nullptr) {
            break;
        }
        if (objects->sub_140800c30(id)) {
            list->sub_140801bb0(id, "");
        }
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast == nullptr) {
            break;
        }
        CommandMob* mob = GetMob(cast);
        if (mob != nullptr) {
            if (!(mob->m_flags58 & 4)) {
                result = 0;
                break;
            }
            mob->Func0C7F90(id, 0);
            ScriptLog(script, 0, "%s:%d", GetCharacterCode(mob->m_charabc), id);
        }
        break;
    }

    case kActHelper73: {
        int id = GetArgs(script, context)[0].i;
        EventCast* cast = QmlIdToEventCast(id);
        if (cast != nullptr) {
            sub_1407efdb0(cast, 0);
            ScriptLog(script, 0, "%d:%s", id, cast->m_spec40.GetCode());
        }
        break;
    }

    case kActSlot28: {
        EventCast* cast = QmlIdToEventCast(GetArgs(script, context)[0].i);
        if (cast != nullptr) {
            cast->vf28();
            ScriptLog(script, 0, "%s", cast->m_spec40.GetCode());
        }
        break;
    }

    case kActSetFlag4: {
        const QuestArg* args = GetArgs(script, context);
        if (args[0].i == 1) {
            g_1415681b8->SetFlag(4, 0);
        } else {
            g_1415681b8->SetFlag(4, 1);
        }
        ScriptLog(script, 0, "%s", args[0].i ? "PLAY" : "STOP");
        break;
    }

    case kActCopyLife: {
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast == nullptr) {
            break;
        }
        EventCast* target = QmlIdToEventCast(args[1].i);
        if (target != nullptr) {
            target->m_life308 = cast->m_life308;
            target->vf42();
        }
        break;
    }

    case kActSetStatePair: {
        const QuestArg* args = GetArgs(script, context);
        CommandBattleState* state = g_1415681c0->m_state4a80;
        if (state != nullptr) {
            state->m_value310 = args[0].i;
            state->m_value314 = args[1].i;
        }
        break;
    }

    case kActHelper81: {
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast != nullptr) {
            sub_1407efdb0(cast, args[1].i == 1);
            ScriptLog(script, 0, "%s:%s", cast->m_spec40.GetCode(), args[1].i ? "TRUE" : "FALSE");
        }
        break;
    }

    case kActChangeModel83:
        result = ChangeModelWithDemo(script, context, 0);
        break;

    case kActSetMasterStage: {
        const QuestArg* args = GetArgs(script, context);
        if (g_1415681b8->m_casts960 == nullptr) {
            break;
        }
        EventCast* cast = g_1415681b8->m_casts960->sub_1407e32f0();
        if (cast != nullptr) {
            cast->SendAttach3Event0(args[0].i);
        }
        break;
    }

    case kActAddTime: {
        const QuestArg* args = GetArgs(script, context);
        CommandBattle* battle = g_1415681c0;
        CommandQuest* quest = g_1415681b8;
        Battle::HudCockpit* hud = battle->m_hud4a58;
        if (hud == nullptr) {
            break;
        }
        CommandBattleTime* time = &battle->m_time58;
        if (time == nullptr) {
            break;
        }
        float elapsed = time->GetElapsed();
        time->GetLimit();
        if (args[0].i == 0) {
            float seconds = args[1].f;
            if (elapsed - seconds > 0.0f) {
                time->AddTime(seconds);
            } else {
                time->SetElapsed(0.0f);
            }
            reinterpret_cast<CommandHud*>(hud)->ShowAddedTime(static_cast<int>(args[1].f));
        }
        quest->SetFlag(8, 1);
        break;
    }

    case kActShowCount: {
        const QuestArg* args = GetArgs(script, context);
        Battle::HudCockpit* hud = g_1415681c0->m_hud4a58;
        if (hud == nullptr) {
            result = 0;
            break;
        }
        if (args[0].i != 0) {
            GetHudPart<Battle::HudSub_09>(hud, 0x1a148)->Show(g_1415681b8->GetKind() == 15 ? 1 : 0, args[1].i);
            if (g_14157f958 != nullptr) {
                g_14157f958->sub_14041d400();
            }
        } else {
            GetHudPart<Battle::HudSub_09>(hud, 0x1a148)->Hide(1);
        }
        break;
    }

    case kActShowParts11: {
        Battle::HudCockpit* hud = g_1415681c0->m_hud4a58;
        if (hud == nullptr) {
            result = 0;
            break;
        }
        Battle::HudSub_11* part = GetHudPart<Battle::HudSub_11>(hud, 0x1a4b0);
        Battle::HudSub_12* second = GetHudPart<Battle::HudSub_12>(hud, 0x1a720);
        if (GetArgs(script, context)[0].i != 0) {
            part->Show();
            reinterpret_cast<CommandHudPart*>(part)->SetFlag(4, 1);
            reinterpret_cast<CommandHudPart*>(second)->sub_14007d6e0(1);
            second->SetShown(1);
        } else {
            part->Hide(1);
            reinterpret_cast<CommandHudPart*>(part)->SetFlag(4, 0);
            reinterpret_cast<CommandHudPart*>(second)->sub_14007d6e0(0);
            second->SetShown(0);
        }
        break;
    }

    case kActUseSecondSkills: {
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast == nullptr) {
            break;
        }
        int on = 0;
        if (args[1].i == 1) {
            on = 1;
        }
        int mask = args[2].i;
        if (mask & 1) {
            cast->vf55(on, -1);
        } else {
            for (unsigned int i = 0; i < 9; i++) {
                if (mask & (2 << i)) {
                    cast->vf55(on, i);
                }
            }
        }
        Battle::HudCockpit* hud = g_1415681c0->m_hud4a58;
        if (hud == nullptr) {
            break;
        }
        if (mask & 0x80000000) {
            CommandMob* mob = GetMob(cast);
            if (mob != nullptr && (mob->m_flags58 & 0x10000)) {
                hud->Forward8650(0, 1);
            }
        }
        if (mask & 0x40000000) {
            hud->Forward8650(0, 2);
        }
        break;
    }

    case kActSetBit11: {
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast != nullptr) {
            if (args[1].i == 1) {
                cast->m_flagWord2f8 &= ~0x800;
            } else {
                cast->m_flagWord2f8 |= 0x800;
            }
        }
        break;
    }

    case kActShowCombo: {
        Battle::HudCockpit* hud = g_1415681c0->m_hud4a58;
        if (hud == nullptr) {
            result = 0;
            break;
        }
        Battle::HudSub_34* combo = GetHudPart<Battle::HudSub_34>(hud, 0x21c60);
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = QmlIdToEventCast(args[2].i);
        if (cast == nullptr || !cast->vf75()) {
            result = 0;
            break;
        }
        int index = args[1].i;
        if (args[0].i == 1) {
            combo->Start(index, cast->GetTeam());
            hud->SetFlags23a40(0x80, 1);
            reinterpret_cast<CommandHudPart*>(combo)->SetFlag(2, 0);
        } else if (index != -1) {
            combo->Start(index, cast->GetTeam());
            reinterpret_cast<CommandHudPart*>(combo)->SetFlag(2, 1);
        } else {
            combo->SetVisible(0);
            reinterpret_cast<CommandHudPart*>(combo)->SetFlag(2, 0);
        }
        break;
    }

    case kActShowPart35: {
        CommandHudPart* part = GetHudPart<CommandHudPart>(g_1415681c0->m_hud4a58, 0x221f0);
        if (GetArgs(script, context)[0].i == 1) {
            part->sub_1401b2c70();
        } else {
            part->sub_1401b28c0(1);
        }
        break;
    }

    case kActLetCastAct: {
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = QmlIdToEventCast(args[1].i);
        if (cast != nullptr) {
            cast->vf29(args[0].i == 1);
        }
        break;
    }

    case kActHelper93:
        result = sub_1407f2df0(script, context);
        break;

    case kActToggleBit30: {
        CommandQuest* quest = g_1415681b8;
        if (quest != nullptr) {
            quest->SetFlag(0x40000000, !quest->HasState(30));
        }
        break;
    }

    case kActShowText27: {
        const QuestArg* args = GetArgs(script, context);
        Battle::HudCockpit* hud = g_1415681c0->m_hud4a58;
        if (args[5].i == 1) {
            GetHudPart<CommandHudPart>(hud, 0x1fba0)->ShowText(ToWide(reinterpret_cast<const char*>(args)));
        } else {
            GetHudPart<CommandHudPart>(hud, 0x1fba0)->HideText(1);
        }
        break;
    }

    case kActStyleCommand: {
        EventCommandWork* work = context->m_work;
        if (work == nullptr) {
            break;
        }
        const QuestArg* args = GetArgs(script, context);
        int first = args[0].i;
        int second = args[1].i;
        int third = args[2].i;
        int fourth = args[3].i;
        CommandQuest* quest = g_1415681b8;
        if (quest == nullptr || quest->m_stylea00 == nullptr) {
            break;
        }
        int type = quest->m_stylea00->GetType();
        if (type != 4 && type != 5) {
            break;
        }
        if (work->GetState() == 0) {
            if (quest->m_stylea10 != nullptr) {
                quest->m_stylea10->Start(first, second, third, fourth, work);
            }
            work->SetState(4);
            result = 0;
        } else if (quest->m_stylea10 != nullptr && quest->m_stylea10->IsRunning()) {
            result = 0;
        }
        break;
    }

    case kActSetInput: {
        int value = GetArgs(script, context)[0].i;
        g_1415681c0->m_input3bb0->sub_1401014d0(value);
        break;
    }

    case kActSetBreak: {
        int value = GetArgs(script, context)[0].i;
        CommandBattle* battle = g_1415681c0;
        battle->SetFlag14Off(value == 1);
        Battle::HudCockpit* hud = battle->m_hud4a58;
        if (hud == nullptr) {
            break;
        }
        if (value == 1) {
            wchar_t text[0x100];
            FormatText(text, 0x100, GetMissionText(0), GetMissionText(4));
            hud->AddMessage(text);
        }
        CommandHudPart* part = sub_1401b4e20(hud, 0);
        if (part != nullptr) {
            part->sub_1401c06e0();
        }
        break;
    }

    case kActWaitObject18:
        if (script->m_object18 != nullptr) {
            script->m_object18->sub_14007ab40();
            script->m_object18->sub_14007abf0();
            if (!script->m_object18->sub_14007ab30()) {
                result = 0;
                break;
            }
        }
        if (script->m_object18 != nullptr) {
            delete script->m_object18;
            script->m_object18 = nullptr;
        }
        break;

    case kActClear414: {
        EventCast* cast = QmlIdToEventCast(GetArgs(script, context)[0].i);
        if (cast != nullptr) {
            cast->m_value414 = -1;
            cast->m_value418 = -1;
        }
        break;
    }

    case kActResetCamera: {
        Battle::CameraManager* camera = Battle::CameraManager::GetInstancePtr();
        if (camera != nullptr) {
            camera->Reset();
            camera->AddFlags(8, 0.0f, 0.0f);
        }
        break;
    }

    case kActShowMapObject:
        result = ShowMapObject(script, context);
        break;

    case kActSwapBodies: {
        const QuestArg* args = GetArgs(script, context);
        if (args == nullptr) {
            break;
        }
        CommandQuest* quest = g_1415681b8;
        if (sub_140818590() && !quest->m_flow930->sub_140806580()) {
            xv2p_DprintfPatched2("SystemBodyChange NotUse Online");
            break;
        }
        if (sub_140816c90()) {
            xv2p_DprintfPatched2("SystemBodyChange NotUse AreaChange");
            break;
        }
        int second_id = args[1].i;
        EventCast* first = QmlIdToEventCast(args[0].i);
        EventCast* second = QmlIdToEventCast(second_id);
        if (first == nullptr) {
            xv2p_DprintfPatched2("SystemBodyChange Failed CastMissing A");
            break;
        }
        if (second == nullptr) {
            xv2p_DprintfPatched2("SystemBodyChange Failed CastMissing B");
            break;
        }
        CommandMob* first_mob = GetMob(first);
        CommandMob* second_mob = GetMob(second);
        if (first_mob == nullptr || second_mob == nullptr || g_1415681c0 == nullptr) {
            result = 0;
            break;
        }
        float first_yaw = first_mob->m_yaw1cb0;
        float second_yaw = second_mob->m_yaw1cb0;
        g_1415681c0->SwapBodies(first_mob->m_index44, second_mob->m_index44);
        first_mob->SetYaw(first_yaw, 1);
        second_mob->SetYaw(second_yaw, 1);
        break;
    }

    case kActSetCastNumbers: {
        const QuestArg* args = GetArgs(script, context);
        if (args == nullptr) {
            break;
        }
        int first = args[0].i;
        int value0 = args[1].i;
        int value1 = args[2].i;
        int value2 = args[3].i;
        int value3 = args[4].i;
        int value4 = args[5].i;
        int last = args[6].i;
        if (last < 0) {
            last = 16;
        }
        CommandQuest* quest = g_1415681b8;
        if (quest == nullptr) {
            break;
        }
        if (quest->m_casts960 != nullptr) {
            quest->m_casts960->sub_1407e4000(first);
        }
        if (quest->m_casts960 != nullptr) {
            quest->m_casts960->sub_1407e3fe0(0, value0);
        }
        if (quest->m_casts960 != nullptr) {
            quest->m_casts960->sub_1407e3fe0(1, value1);
        }
        if (quest->m_casts960 != nullptr) {
            quest->m_casts960->sub_1407e3fe0(2, value2);
        }
        if (quest->m_casts960 != nullptr) {
            quest->m_casts960->sub_1407e3fe0(3, value3);
        }
        if (quest->m_casts960 != nullptr) {
            quest->m_casts960->sub_1407e3fe0(4, value4);
        }
        if (quest->m_casts960 != nullptr) {
            quest->m_casts960->sub_1407e3e30(last);
        }
        if (!quest->HasState(8)) {
            quest->sub_1408138a0();
        }
        quest->SetFlag(0x100, 1);
        quest->SetFlag(0x40000, 1);
        quest->SetFlag(0x800000, 1);
        break;
    }

    case kActSetHudParts: {
        const QuestArg* args = GetArgs(script, context);
        if (args == nullptr) {
            break;
        }
        int kind = args[0].i;
        if (g_1415681c0 == nullptr) {
            break;
        }
        Battle::HudCockpit* hud = g_1415681c0->m_hud4a58;
        if (hud == nullptr) {
            break;
        }
        hud->SetFlags23a44(1, args[1].i == 0);
        switch (kind) {
        case 0:
            SetHudParts(hud, 0x5f);
            break;
        case 1:
            SetHudParts(hud, 3);
            break;
        }
        break;
    }

    case kActSetCastFlags3e0: {
        const QuestArg* args = GetArgs(script, context);
        if (args == nullptr) {
            break;
        }
        int on = args[1].i != 0;
        int mask = args[2].i;
        float value = args[3].f;
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast != nullptr) {
            cast->vf102(on, mask, value);
        }
        break;
    }

    case kActShowHint: {
        const QuestArg* args = GetArgs(script, context);
        if (args == nullptr) {
            break;
        }
        if (args[5].i != 0) {
            xv2p_DprintfPatched2("HintTextNotEntry");
            break;
        }
        wchar_t text[20];
        mbstowcs(text, reinterpret_cast<const char*>(args), 20);
        Battle::TtlBtlHudHint::SetMessage(text);
        break;
    }

    case kActHelper111: {
        const QuestArg* args = GetArgs(script, context);
        result = sub_1407f58e0(script, context, args[0].i, args[1].i, args[2].i, args[4].f, args[3].i);
        break;
    }

    case kActPowerUpWithText: {
        const QuestArg* args = GetArgs(script, context);
        result = PowerUpWithDemo(script, context, args[0].i, args[1].i, args[2].i, args[3].i);
        break;
    }

    case kActSetVar: {
        const QuestArg* args = GetArgs(script, context);
        if (context->m_vars != nullptr) {
            SetVar(context->m_vars, args[6].i, reinterpret_cast<const char*>(args));
        }
        break;
    }

    case kActHelper114:
        result = sub_1407f3530(script, context);
        break;

    case kActCastTalk: {
        const QuestArg* args = GetArgs(script, context);
        result = RequestCastTalk(script, args[0].i, args[1].i, args[2].i, args[3].i);
        break;
    }

    case kActStartCustomBgm: {
        CommandQuest* quest = g_1415681b8;
        if (quest->HasState(28)) {
            xv2p_DprintfPatched2("[CustomBgmActiveStart] CustomBgmRun. EventCancel!");
            break;
        }
        CommandBattle* battle = g_1415681c0;
        QuestBGM* bgm = quest->m_bgm950;
        if (bgm == nullptr) {
            xv2p_DprintfPatched2("[CustomBgmActiveStart] QuestBgmSystemNone. EventCancel!");
            break;
        }
        if (bgm->GetType() != 0) {
            xv2p_DprintfPatched2("[CustomBgmActiveStart] QuestBgmSystemNotDefault. EventCancel!");
            break;
        }
        const QuestArg* args = GetArgs(script, context);
        int cue = args[0].i;
        int fade = args[1].i;
        Sound::StopBankType(1, 0);
        quest->SetFlag(0x10000000, 1);
        battle->StartBgm(sub_140857960(), 1, fade);
        bgm->PlayDirect(cue, 100, fade);
        break;
    }

    case kActStopCustomBgm: {
        CommandQuest* quest = g_1415681b8;
        if (!quest->HasState(28)) {
            xv2p_DprintfPatched2("[CustomBgmActiveFinish] CustomBgmRun. EventCancel!");
            break;
        }
        CommandBattle* battle = g_1415681c0;
        QuestBGM* bgm = quest->m_bgm950;
        if (bgm == nullptr) {
            xv2p_DprintfPatched2("[CustomBgmActiveFinish] QuestBgmSystemNone. EventCancel!");
            break;
        }
        if (bgm->GetType() != 0) {
            xv2p_DprintfPatched2("[CustomBgmActiveFinish] QuestBgmSystemNotDefault. EventCancel!");
            break;
        }
        quest->SetFlag(0x10000000, 0);
        battle->StartBgm(0, 0, 0);
        bgm->FadeOut(0, 1);
        Sound::StopBankType(1, 0);
        break;
    }

    case kActReloadCast: {
        if (sub_140818590()) {
            xv2p_DprintfPatched2("CharaReset SingleOnly!");
            break;
        }
        EventCast* cast = QmlIdToEventCast(GetArgs(script, context)[0].i);
        if (cast != nullptr) {
            cast->vf19(0, 1, 1);
        }
        break;
    }

    case kActSetMobValue6630: {
        const QuestArg* args = GetArgs(script, context);
        if (args == nullptr) {
            break;
        }
        int on = args[1].i != 0;
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast == nullptr) {
            break;
        }
        CommandMob* mob = GetMob(cast);
        if (mob != nullptr) {
            mob->SetValue6630(on);
        }
        break;
    }

    case kActCalculate: {
        const QuestArg* args = GetArgs(script, context);
        CommandQuest* quest = g_1415681b8;
        int index = args[0].i;
        int operation = args[1].i;
        int value = 0;
        int old = quest->GetValue(index);
        int operand = GetOperand(args[2].i, args[3].i);
        switch (operation) {
        case 0:
            value = operand;
            break;
        case 1:
            value = old + operand;
            break;
        case 2:
            value = old - operand;
            break;
        case 3:
            value = old * operand;
            break;
        case 4:
            if (operand != 0) {
                value = old / operand;
            }
            break;
        case 5:
            if (operand != 0) {
                value = old % operand;
            }
            break;
        default:
            xv2p_DprintfPatched2("eventExec_QuestValue Error!! Not Found Operator Type");
            break;
        }
        if (static_cast<unsigned int>(index) <= 127) {
            int before = quest->m_values1d8[index];
            quest->m_values1d8[index] = value;
            g_1415681c0->ShowNotice(index, before, value);
        }
        xv2p_DprintfPatched2("**Packet Send [%d:%d,%d][QuestValue]%d,%d", script->m_value08, context->m_state,
                             context->m_event, args[0].i, args[1].i);
        break;
    }

    case kActSetStatFromValue: {
        const QuestArg* args = GetArgs(script, context);
        int value = g_1415681b8->GetValue(args[2].i);
        SetCastStat(args[0].i, args[1].i, value, "");
        GetCastCode(args[0].i);
        break;
    }

    case kActLimitLife: {
        const QuestArg* args = GetArgs(script, context);
        CommandQuest* quest = g_1415681b8;
        int id = args[0].i;
        float ratio = Clamp(static_cast<float>(quest->GetValue(args[1].i)) * 0.01f, 0.01f, 1.0f);
        EventCast* cast = QmlIdToEventCast(id);
        if (cast == nullptr) {
            break;
        }
        if (!quest->m_flow930->sub_1408064f0()) {
            if (!(cast->m_flags304 & 0x100) || !cast->IsSpawned()) {
                break;
            }
        }
        float life = ratio * cast->m_lifeMax314;
        if (life < cast->m_life308) {
            cast->m_life308 = life;
            cast->vf42();
            ScriptLog(script, 0, "%s:%f", cast->m_spec40.GetCode(), life);
        }
        break;
    }

    case kActShareLife: {
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast == nullptr) {
            break;
        }
        EventCast* target = QmlIdToEventCast(args[1].i);
        if (target == nullptr) {
            break;
        }
        float life_max = cast->m_lifeMax314;
        float life = cast->m_life308;
        float given = args[2].f * 0.01f;
        float rest = Clamp(1.0f - given, 0.0f, 1.0f);
        given = Clamp(given, 0.0f, 1.0f);
        cast->m_lifeMax314 = AtLeast(rest * life_max, 1.0f);
        cast->m_life308 = AtLeast(rest * life, 1.0f);
        cast->vf42();
        cast->vf43();
        target->m_lifeMax314 = AtLeast(given * life_max, 1.0f);
        target->m_life308 = AtLeast(given * life, 1.0f);
        target->vf42();
        target->vf43();
        break;
    }

    case kActAddCrystals: {
        const QuestArg* args = GetArgs(script, context);
        if (args == nullptr || g_14157f958 == nullptr) {
            break;
        }
        CommandBattle* battle = g_1415681c0;
        if (!battle->IsGbb()) {
            break;
        }
        CommandCrystals* crystals = &battle->m_crystalsd5e0;
        if (crystals == nullptr) {
            break;
        }
        EventCast* cast = QmlIdToEventCast(-1);
        if (cast == nullptr || cast->m_kind2dc != args[0].i) {
            break;
        }
        CommandMob* mob = GetMob(cast);
        if (mob == nullptr || mob->m_index44 < 0) {
            break;
        }
        switch (args[1].i) {
        case 0:
            crystals->sub_1401a0a80(mob->m_index44, static_cast<int>(args[2].f), 7, 1, -1, -1);
            break;
        case 1:
            crystals->sub_1401a0a80(mob->m_index44, static_cast<int>(-args[2].f), 7, 0, -1, -1);
            break;
        }
        break;
    }

    case kActSendEvent126: {
        const QuestArg* args = GetArgs(script, context);
        if (args == nullptr) {
            break;
        }
        int index = context->m_index;
        int event = args[0].i;
        if (script->m_runtime48 != nullptr) {
            script->m_runtime48->AddFlags(1);
        }
        if (g_1415681b8 != nullptr) {
            CommandNotice notice;
            notice.m_script00 = script->m_value08;
            notice.m_value04 = event;
            notice.m_index08 = index;
            notice.m_kind0c = 0x110;
            g_1415681b8->m_flow930->sub_140806f80(&notice);
        }
        break;
    }

    case kActSetCrystalMission: {
        const QuestArg* args = GetArgs(script, context);
        if (args == nullptr) {
            break;
        }
        CommandBattle* battle = g_1415681c0;
        if (!battle->IsGbb()) {
            break;
        }
        CommandCrystals* crystals = &battle->m_crystalsd5e0;
        if (crystals == nullptr) {
            break;
        }
        CommandCrystalMissions* missions = &crystals->m_missions1cd0;
        if (missions == nullptr) {
            break;
        }
        switch (args[1].i) {
        case 0:
            missions->sub_1401a55c0(1, args[0].i, reinterpret_cast<const char*>(&args[2]));
            missions->sub_1401a55c0(2, args[0].i, reinterpret_cast<const char*>(&args[5]));
            break;
        case 1:
            missions->sub_1401a5680(1, args[0].i, reinterpret_cast<const char*>(&args[2]));
            missions->sub_1401a5680(2, args[0].i, reinterpret_cast<const char*>(&args[5]));
            break;
        }
        break;
    }

    case kActPlayMusic: {
        if (g_1415681b8->HasState(28)) {
            xv2p_DprintfPatched2("CustomBgm Enable. EventCancel!");
            break;
        }
        const QuestArg* args = GetArgs(script, context);
        EventCommandWork* work = context->m_work;
        if (work == nullptr || static_cast<unsigned int>(args[0].i) > 3) {
            break;
        }
        int bank = g_14110fe80[args[0].i];
        switch (work->GetState()) {
        case 0:
            Sound::StopBankType(1, 0);
            if (bank >= 0) {
                Sound::CreateAndPlayCue(bank, args[1].i, 0, nullptr, nullptr, nullptr, nullptr, -1.0f, args[2].i, 0, 0);
            }
            work->SetTime(static_cast<float>(args[2].i) * 0.001f);
            work->SetState(4);
            result = 0;
            break;
        case 4:
            if (CountDown(work) > 0.0f) {
                result = 0;
            }
            break;
        }
        break;
    }

    case kActSetErodeMode: {
        const QuestArg* args = GetArgs(script, context);
        if (args != nullptr && g_1415681b8->m_shenrona18 != nullptr) {
            g_1415681b8->m_shenrona18->SetMode(args[0].i);
        }
        break;
    }

    case kActCountErode: {
        CommandQuest* quest = g_1415681b8;
        if (quest->m_shenrona18 != nullptr) {
            quest->m_shenrona18->Count();
        }
        Battle::HudCockpit* hud = g_1415681c0->m_hud4a58;
        if (hud == nullptr) {
            result = 0;
            break;
        }
        CommandHudPart* part = GetHudPart<CommandHudPart>(hud, 0x228f0);
        part->sub_1402487a0();
        part->SetFlag(4, 1);
        if (quest->m_shenrona18 == nullptr || quest->m_shenrona18->m_count14 < 3) {
            part->SetFlag(0x10, 1);
        }
        break;
    }

    case kActStartErode: {
        const QuestArg* args = GetArgs(script, context);
        CommandQuest* quest = g_1415681b8;
        if (args != nullptr && quest != nullptr && quest->sub_1400d03b0() && quest->m_shenrona18 != nullptr) {
            quest->m_shenrona18->StartErode(args[0].i, args[1].i, args[2].i, args[3].f * 0.01f, &args[4]);
        }
        break;
    }

    case kActShowErode: {
        const QuestArg* args = GetArgs(script, context);
        CommandQuest* quest = g_1415681b8;
        if (args != nullptr && quest != nullptr && quest->sub_1400d03b0() && quest->m_shenrona18 != nullptr) {
            quest->m_shenrona18->ShowErode(args[0].i);
        }
        break;
    }

    case kActSetShenronPoints:
        result = SetShenronPoints(script, context);
        break;

    case kActSetErodePhase: {
        const QuestArg* args = GetArgs(script, context);
        CommandQuest* quest = g_1415681b8;
        if (args != nullptr && quest != nullptr && quest->sub_1400d03b0() && quest->m_shenrona18 != nullptr) {
            quest->m_shenrona18->SetPhase(0, args[0].i);
        }
        break;
    }

    case kActPlayShenronEvent: {
        const QuestArg* args = GetArgs(script, context);
        EventCommandWork* work = context->m_work;
        if (work == nullptr) {
            break;
        }
        CommandQuest* quest = g_1415681b8;
        CommandBattle* battle = g_1415681c0;
        if (battle->m_hud4a58 == nullptr) {
            result = 0;
            break;
        }
        if (IsEventDemoBusy()) {
            xv2p_DprintfPatched2("eventExec_PlayShenronEvent wait....");
            result = 0;
            break;
        }
        switch (work->GetState()) {
        case 0:
            if (quest->m_eventDemo910 != nullptr) {
                quest->m_eventDemo910->Setup(2, args[0].i, battle->m_stage6f20, -1, 0.0f, nullptr);
            }
            if (quest->m_eventDemo910 != nullptr) {
                quest->m_eventDemo910->Start(1, 0);
            }
            work->SetState(7);
            result = 0;
            break;
        case 7:
            if (quest->m_eventDemo910 != nullptr && quest->m_eventDemo910->IsActive()) {
                result = 0;
            }
            break;
        default:
            result = 0;
            break;
        }
        break;
    }

    case kActPlayToolDemo:
        result = PlayToolDemo(script, context);
        break;

    case kActPlayMusicWithBeat: {
        if (g_1415681b8->HasState(28)) {
            xv2p_DprintfPatched2("CustomBgm Enable. EventCancel!");
            break;
        }
        const QuestArg* args = GetArgs(script, context);
        EventCommandWork* work = context->m_work;
        if (work == nullptr || static_cast<unsigned int>(args[0].i) > 3) {
            break;
        }
        int bank = g_14110fe80[args[0].i];
        switch (work->GetState()) {
        case 0:
            Sound::StopBankType(1, 0);
            if (bank >= 0) {
                Sound::Handle* handle = Sound::CreateHandle(bank, 0);
                CommandQuest* quest = g_1415681b8;
                quest->GetAsync()->m_handle28 = handle;
                CommandAsync* async = quest->GetAsync();
                SetPlayerCallback(handle->GetPlayer(), OnMusicEvent, async);
                Sound::PlayExistingCue(bank, args[1].i, handle, 0, nullptr, nullptr, nullptr, nullptr, -1.0f, args[3].i,
                                       0, args[2].i);
            }
            work->SetTime(static_cast<float>(args[3].i) * 0.001f);
            work->SetState(4);
            result = 0;
            break;
        case 4:
            if (CountDown(work) > 0.0f) {
                result = 0;
            }
            break;
        }
        break;
    }

    case kActSetMusicBlock: {
        const QuestArg* args = GetArgs(script, context);
        Sound::SetCuePlaybackFlag(g_14110fe80[args[0].i], args[1].i);
        break;
    }

    case kActPlayVfx: {
        const QuestArg* args = GetArgs(script, context);
        if (args != nullptr) {
            MobVfxParam param;
            param.m_effectId00 = args[2].i;
            param.m_owner08 = g_1415681b8->m_vfxOwner958;
            Vfx::Manager::GetInstancePtr()->Play(&param, args[0].i, args[1].i, 0, -1, -1);
        }
        break;
    }

    case kActStopVfx: {
        const QuestArg* args = GetArgs(script, context);
        if (args != nullptr) {
            MobVfxParam param;
            param.m_effectId00 = args[2].i;
            param.m_owner08 = g_1415681b8->m_vfxOwner958;
            Vfx::Manager::GetInstancePtr()->Stop(&param, args[0].i, args[1].i);
        }
        break;
    }

    case kActShowErodeGauge: {
        const QuestArg* args = GetArgs(script, context);
        CommandQuest* quest = g_1415681b8;
        Battle::HudCockpit* hud = g_1415681c0->m_hud4a58;
        if (hud == nullptr) {
            result = 0;
            break;
        }
        CommandHudPart* part = GetHudPart<CommandHudPart>(hud, 0x228f0);
        switch (args[0].i) {
        case 1:
            part->sub_140248b50();
            break;
        case 2:
            part->sub_140248360(1);
            break;
        }
        if (args[1].i == 0) {
            break;
        }
        switch (quest->m_shenrona18 != nullptr ? quest->m_shenrona18->m_mode10 : -1) {
        case 0:
            part->SetFlag(8, 0);
            part->sub_1402487f0(9, 50.0f);
            part->sub_140248170(1);
            break;
        case 1:
            part->SetFlag(8, 1);
            part->sub_1402487f0(9, 0.0f);
            part->sub_140248170(0);
            break;
        }
        break;
    }

    case kActText144: {
        const char* text = reinterpret_cast<const char*>(GetArgs(script, context));
        if (text != nullptr) {
            sub_14082c650(std::string(text));
        }
        break;
    }

    case kActEndEvent: {
        EventCommandWork* work = context->m_work;
        CommandQuest* quest = g_1415681b8;
        switch (work->GetState()) {
        case 0:
            if (script->m_runtime48 != nullptr) {
                script->m_runtime48->AddFlags(1);
            }
            work->SetState(4);
            result = 0;
            break;
        case 4:
            if (quest->m_talk940 != nullptr && quest->m_talk940->IsFinished(-1)) {
                work->SetState(7);
            }
            result = 0;
            break;
        case 7: {
            CommandNotice notice;
            notice.m_script00 = script->m_value08;
            notice.m_value04 = context->m_state;
            notice.m_index08 = context->m_index;
            notice.m_kind0c = 0x120;
            quest->m_flow930->sub_140806f80(&notice);
            break;
        }
        }
        break;
    }

    case kActChooseBuffs:
        result = ChooseAllstarBuffs(script, context);
        break;

    case kActSlot56: {
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast == nullptr) {
            break;
        }
        int on = 0;
        if (args[1].i == 1) {
            on = 1;
        }
        if (cast->m_spec40.GetQuestCharaId() >= 0) {
            cast->vf56(on);
        }
        break;
    }

    case kActStartForm: {
        const QuestArg* args = GetArgs(script, context);
        int form = args[1].i;
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast == nullptr) {
            break;
        }
        CommandMob* mob = GetMob(cast);
        if (mob == nullptr) {
            break;
        }
        CommandBattleState* state = g_1415681c0->m_state4a80;
        if (state == nullptr) {
            break;
        }
        int old = state->sub_140181aa0();
        state->sub_140183fe0(8);
        int part = 0;
        int place = 0;
        if (Battle::MobStateUtil::GetPart(mob->m_action11d0.GetActiveSkillData(), form, &part, &place)) {
            mob->StartForm(part, 1, place, 0, 0, 0, 0.0f);
        }
        state->sub_140183fe0(old);
        break;
    }

    case kActSetBattlePart4ef0: {
        int value = GetArgs(script, context)[0].i;
        if (value != 1 && value != 2) {
            break;
        }
        if (g_1415681c0 != nullptr) {
            CommandBattlePart* part = &g_1415681c0->m_part4ef0;
            if (part != nullptr) {
                part->sub_14016e2e0(value);
            }
        }
        break;
    }

    case kActStartHide: {
        const HideArgs* args = reinterpret_cast<const HideArgs*>(GetArgs(script, context));
        EventCast* cast = QmlIdToEventCast(args->cast);
        if (cast == nullptr) {
            break;
        }
        CommandMob* mob = GetMob(cast);
        if (mob != nullptr && mob->m_kind40 == 3) {
            mob->sub_1400bb170(args->color[0], args->color[1], args->color[2], args->value06, args->value04,
                               args->values[4], args->values[0], args->values[1], args->values[2], args->values[3],
                               args->values[5]);
        }
        break;
    }

    case kActCallHelp: {
        const QuestArg* args = GetArgs(script, context);
        if (g_1415681b8 != nullptr && g_1415681b8->sub_140053600()) {
            CommandRefresher* refresher = sub_140064940();
            if (refresher != nullptr) {
                refresher->sub_140063ce0(args[0].i, args[1].i);
            }
        }
        break;
    }

    case kActKind3First: {
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast == nullptr) {
            break;
        }
        CommandMob* mob = GetMob(cast);
        if (mob != nullptr && mob->m_kind40 == 3) {
            mob->sub_1400bb0d0(static_cast<float>(args[1].i), 0);
        }
        break;
    }

    case kActHelper153:
        result = sub_1407f2c60(script, context);
        break;

    case kActLoadVoices: {
        EventCommandWork* work = context->m_work;
        if (work == nullptr) {
            break;
        }
        CommandVoices* voices = g_14157fa70;
        if (voices == nullptr) {
            break;
        }
        switch (work->GetState()) {
        case 0:
            voices->Load();
            work->SetState(7);
            result = 0;
            break;
        case 7:
            if (!voices->IsReady()) {
                result = 0;
            }
            break;
        default:
            result = 0;
            break;
        }
        break;
    }

    case kActMobObjectA00: {
        int id = GetArgs(script, context)[0].i;
        if (g_1415681b8 == nullptr) {
            break;
        }
        EventCast* cast = g_1415681b8->FindCast(id);
        if (cast == nullptr) {
            break;
        }
        CommandMob* mob = GetMob(cast);
        if (mob != nullptr && mob->m_objecta00 != nullptr) {
            mob->m_objecta00->Func102810();
        }
        break;
    }

    case kActKind3Second: {
        const QuestArg* args = GetArgs(script, context);
        EventCast* cast = QmlIdToEventCast(args[0].i);
        if (cast == nullptr) {
            break;
        }
        CommandMob* mob = GetMob(cast);
        if (mob != nullptr && mob->m_kind40 == 3) {
            mob->sub_1400bb160(args[1].f);
        }
        break;
    }

    case kActKind3Third: {
        EventCast* cast = QmlIdToEventCast(GetArgs(script, context)[0].i);
        if (cast == nullptr) {
            break;
        }
        CommandMob* mob = GetMob(cast);
        if (mob != nullptr && mob->m_kind40 == 3) {
            mob->sub_1400bb280();
        }
        break;
    }

    case kActEndDemo:
        result = EndDemo(script, context);
        break;

    case kActLockGates: {
        CommandQuest* quest = g_1415681b8;
        if (quest != nullptr) {
            quest->SetFlag(0x200, 1);
            if (quest->m_areaChange908 != nullptr) {
                quest->m_areaChange908->LockGate(static_cast<short>(g_1415681c0->m_stage6f20), 0);
                xv2p_DprintfPatched2("Area Gate Lock  eventExec_EventEnd stage [%d]", g_1415681c0->m_stage6f20);
            }
        }
        break;
    }

    case kActSetGate: {
        const QuestArg* args = GetArgs(script, context);
        if (g_1415681b8 != nullptr) {
            result = g_1415681b8->SetGate(args[0].i, args[1].i, args[2].i > 0, args[3].i != 0, 0);
        }
        ScriptLog(script, 0, "%d->%d,%s demo:%s:", args[0].i, args[1].i, args[2].i ? "TRUE" : "FALSE",
                  args[3].i ? "TRUE" : "FALSE");
        break;
    }

    case kActTalk: {
        const QuestArg* args = GetArgs(script, context);
        int talk = args[0].i;
        int priority = args[1].i;
        int stage = args[2].i;
        if (talk >= 0 && (g_1415681c0->m_stage6f20 == stage || stage == -1)) {
            RequestTalk(0xc, talk, priority, -1, -1, -1, 1, -1, -1, -1, 0);
        }
        break;
    }

    case kActChangeStage:
        result = ChangeStage(script, context);
        break;

    case kActTalkCast: {
        const QuestArg* args = GetArgs(script, context);
        int stage = args[2].i;
        if (g_1415681c0->m_stage6f20 != stage && stage != -1) {
            break;
        }
        int talk = args[0].i;
        if (talk >= 0) {
            int chara = -1;
            int costume = -1;
            int face = -1;
            int id = args[4].i;
            EventCast* cast = QmlIdToEventCast(id);
            if (cast != nullptr) {
                chara = cast->m_spec40.GetChara();
                costume = cast->m_spec40.GetCostume();
                face = cast->m_value368;
            }
            RequestTalk(0xc, talk, args[1].i, chara, -1, -1, 1, costume, face, id, 0);
        }
        break;
    }

    case kActStockLine: {
        CommandQuest* quest = g_1415681b8;
        if (quest != nullptr && quest->m_talk940 != nullptr) {
            quest->m_talk940->PlayStockLine(GetArgs(script, context)[0].i);
        }
        break;
    }

    case 34:   // left out: drops
    case 78:   // left out: save data
    case 79:   // left out: save data
    case 98:   // left out: save data
    case 137:  // left out: save data
    case 142:  // left out: save data
        break;
    }
    return result;
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
