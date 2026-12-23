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
#include "Game/Quest/QuestBGM.h"
#include "Game/Sound/System.h"

namespace XG {
namespace Game {
namespace Quest {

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
inline CommandTitle* GetTitle(Battle::HudCockpit* hud) {
    return reinterpret_cast<CommandTitle*>(reinterpret_cast<char*>(hud) + 0x1b4a8);
}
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

    case kCondHelper10:
    case kCondHelper13:
        result = TestCastNumbers(script, context);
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

    case kActHelper2:
        result = sub_1407f1f30(script, context, 1);
        break;

    case kActHelper3:
        result = sub_1407f1f30(script, context, 0);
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

    case kActHelper12:
    case kActHelper16:
        result = sub_1407f1b80(script, context);
        break;

    case kActHelper13:
    case kActHelper17:
        result = sub_1407f1920(script, context);
        break;

    case kActHelper14:
    case kActHelper18:
        result = sub_1407f1810(script, context);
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

    case kActHideStart: {
        CommandBattle* battle = g_1415681c0;
        CommandQuest* quest = g_1415681b8;
        EventCast* host = quest->GetHost();
        if (host != nullptr && host->m_spec40.GetQuestCharaId() >= 0 && quest->m_talk940 != nullptr &&
            quest->m_talk940->GetCommonTalk() != nullptr) {
            quest->m_talk940->GetCommonTalk()->SayRandom(8, 1, 0);
        }
        if (battle->m_hud4a58 != nullptr) {
            HideMessage(battle->m_hud4a58, 0x5f);
        }
        quest->SetFlag(0x20000, 0);
        break;
    }

    case kActAction21: {
        CommandQuest* quest = g_1415681b8;
        quest->sub_1408138a0();
        Battle::HudCockpit* hud = g_1415681c0->m_hud4a58;
        HideMessage(hud, 0x5f);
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

    case kActHidePlayers: {
        int hidden = GetArgs(script, context)[0].i == 1;
        CommandBattle* battle = g_1415681c0;
        for (int i = 0; i < GetPlayerCount(); i++) {
            EventCast* cast = FindTeamCast(battle->GetPlayer(i));
            if (cast != nullptr) {
                cast->vf29(hidden);
            }
        }
        break;
    }

    case kActChangeState:
    case kActChangeState69:
        RequestState(script, GetArgs(script, context)[0].i, context->m_index);
        break;

    case kActAppear1:
        result = AppearWithDemo(script, context, 1);
        break;

    case kActLeaveDemo:
        result = sub_1407f2410(script, context);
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
        result = sub_1407f2910(script, context);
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

    case kActSetInvincible: {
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

    case kActAppear2:
        result = AppearWithDemo(script, context, 2);
        break;

    case kActAppear3:
        result = AppearWithDemo(script, context, 3);
        break;

    case kActHelper46:
        result = sub_1407f1c20(script, context);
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

    case kActHelper49: {
        const QuestArg* args = GetArgs(script, context);
        result = sub_1407f55d0(script, context, args[0].i, args[1].i, args[2].i, -1);
        break;
    }

    case kActSetMember: {
        const QuestArg* args = GetArgs(script, context);
        if (args[1].i == 1) {
            g_1415681b8->sub_14080bb20(args[0].i);
        } else {
            g_1415681b8->sub_1408138c0(args[0].i);
        }
        ScriptLog(script, 0, "%d,%s", args[0].i, args[1].i ? "TRUE" : "FALSE");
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
