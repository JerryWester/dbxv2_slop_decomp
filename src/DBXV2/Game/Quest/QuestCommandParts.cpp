// The commands of the quest scripts that have a function of their own. The two
// switches are in QuestCommands.cpp.
#include "Game/Quest/QuestCommandViews.h"

#include "Game/Battle/CameraManager.h"
#include "Game/Battle/Shot/Manager.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/Message/TextDrawManager.h"
#include "Game/Common/SceneShaderParam.h"
#include "Game/Demo/Actor.h"
#include "Game/Menu/QTheme.h"
#include "Game/Pe/Manager.h"
#include "Game/Quest/EventDemo.h"
#include "Game/Vfx/Manager.h"

namespace XG {
namespace Game {
namespace Quest {

// The stage of the battle (dat_1415827e8). GUESS: names.
struct CommandStage {
    void sub_140268580();
    void Setup(int kind);  // 0x140268590, sets up the map and the gates
    void sub_14026aa80();
    void sub_14026acd0();

    unsigned char m_unknown000[0x928];
    int m_value928;
};
extern CommandStage* g_1415827e8;

// Demo::PlayParam: which cutscene.
struct CommandPlayParam {
    CommandPlayParam()
        : m_value20(0), m_value28(nullptr), m_value30(0), m_value34(-1), m_frameRate38(Common::GetRenderFrameRate()) {}

    std::string m_path00;
    int m_value20;
    void* m_value28;
    int m_value30;
    int m_value34;
    float m_frameRate38;
};
// Demo::MainSystem, with two folded functions.
struct CommandDemoSystem {
    void CreatePlayer(const CommandPlayParam& param);  // 0x1403792c0
    Demo::Actor* GetActor();                           // 0x1402b06a0
    void RestartTimer();                               // 0x1402a91c0
};
// Quest::EventDemo: all callers give SetTalk seven numbers.
struct CommandDemo {
    void SetTalk(int player, int a, int talk, int scene, int b, int c, int d);  // 0x1407e89a0
};

inline CommandMob* GetMob(EventCast* cast) { return reinterpret_cast<CommandMob*>(cast->vf37()); }
inline int GetStage(EventCast* cast) { return cast->GetCharaCode(); }  // see QuestCommands.cpp
inline CommandDemo* GetDemo(CommandQuest* quest) { return reinterpret_cast<CommandDemo*>(quest->m_eventDemo910); }
inline CommandTitle* GetTitle(Battle::HudCockpit* hud) {
    return reinterpret_cast<CommandTitle*>(reinterpret_cast<char*>(hud) + 0x1b4a8);
}

const char* GetCastCode(int cast) {
    EventCast* found = g_1415681b8->GetCast(cast);
    return found != nullptr ? found->m_spec40.GetCode() : "NULL";
}

// Hides the picture before another stage or a cutscene comes and opens the
// loading screen. Gives the name of the kind.
void FadeOutForChange(QuestScript* script, int kind, char* name, int hold, int value) {
    if (kind == 3) {
        return;
    }
    Common::ScrFade* fade = Common::g_141568230;
    fade->SetDuration(0.1f);
    const char* kind_name;
    int load;
    Common::ScrFade::Color color;
    switch (kind) {
    case 1:
        load = 2;
        kind_name = "black";
        color.rgba = 0xff000000;
        fade->SetColor(color);
        fade->StartFadeOut();
        break;
    case 2:
        load = 0;
        kind_name = "NonBG";
        break;
    default:
        load = 1;
        kind_name = "White";
        color.rgba = 0xffffffff;
        fade->SetColor(color);
        fade->StartFadeOut();
        break;
    }
    if (g_1415681b8->m_areaChange908 != nullptr) {
        g_1415681b8->m_areaChange908->OpenLoad(load, hold, value);
    }
    strcpy(name, kind_name);
}

// Action 58 (stage, fade): moves the player to another stage.
int ChangeStage(QuestScript* script, EventContext* context) {
    enum { kStart = 0, kWait = 7 };
    const QuestArg* args = GetArgs(script, context);
    EventCommandWork* work = context->m_work;
    if (work == nullptr) {
        return 1;
    }
    int stage = args[0].i;
    CommandBattle* battle = g_1415681c0;
    CommandQuest* quest = g_1415681b8;
    switch (work->GetState()) {
    case kStart: {
        int kind = args[1].i;
        int load;
        switch (kind) {
        case 1:
            load = 2;
            break;
        case 2:
            load = 0;
            break;
        default:
            load = 1;
            break;
        }
        if (g_1415681b8->m_areaChange908 == nullptr || g_1415681b8->m_areaChange908->NeedLoad(load)) {
            // The loading screen of the last change has to be gone.
            AreaChange* change = g_1415681b8->m_areaChange908;
            if (change != nullptr) {
                change->CloseLoad();
                if (!change->IsLoadSuspended()) {
                    break;
                }
            }
        }
        Battle::CameraManager::GetInstancePtr()->AddFlags(2, 0.0f, 0.0f);
        battle->m_previous6f24 = battle->m_stage6f20;
        if (quest->m_casts960 != nullptr) {
            quest->m_casts960->SetStage(battle->m_stage6f20, stage);
        }
        battle->m_stage6f20 = stage;
        battle->SetChangeKind(args[1].i);
        char name[16];
        FadeOutForChange(script, kind, name, kind != 2 && kind != 4, 0);
        if (kind == 2) {
            Common::ScrFade* fade = Common::g_141568230;
            Common::ScrFade::Color color;
            color.rgba = 0xffffffff;
            fade->SetColor(color);
            fade->SetDuration(150.0f);
            fade->StartFadeIn();
            Common::Message::GetSharedTextDrawManager()->UpdateSettings(1, 1);
        }
        work->SetState(kWait);
        break;
    }
    case kWait:
        if (battle->m_isChanging6f28 == 0) {
            EventCast* host = quest->GetHost();
            if (host != nullptr) {
                host->SetMaster(stage);  // its stage, see GetStage
            }
            if (g_1415681b8->m_areaChange908 != nullptr) {
                g_1415681b8->m_areaChange908->SetLoadWait(10, -1);
            }
            Battle::CameraManager* camera = Battle::CameraManager::GetInstancePtr();
            if (camera != nullptr) {
                camera->Reset();
                camera->RemoveFlags(2);
            }
            return 1;
        }
        break;
    }
    return 0;
}

// Action 9 (not used, hidden, show, value): takes the cutscene away and puts
// the battle back as it was.
int EndDemo(QuestScript* script, EventContext* context) {
    struct Args {
        int m_unused00;
        int m_hidden04;
        short m_show08;
        short m_stageKind0a;
    };
    const Args* args = reinterpret_cast<const Args*>(GetArgs(script, context));
    if (args == nullptr) {
        return 1;
    }
    EventVars* vars = context->m_vars;
    if (vars == nullptr) {
        return 1;
    }
    Demo::MainSystem* demo = Demo::g_1415681e0;
    Common::ScrFade* fade = Common::g_141568230;
    CommandBattle* battle = g_1415681c0;
    CommandQuest* quest = g_1415681b8;
    if (fade->IsDrawable() && demo->m_player18 != nullptr) {
        demo->m_player18->SetUnknown148(1);  // GUESS: 0x140109d60 is a folded setter
    }
    if (Vfx::Manager::GetInstancePtr() != nullptr) {
        Vfx::Manager::GetInstancePtr()->Func39D0(-1);
    }
    demo->Finalize();
    if (Battle::Shot::Manager::GetInstancePtr() != nullptr) {
        Battle::Shot::Manager::GetInstancePtr()->PostUpdate();
    }
    if (Pe::Manager::GetInstancePtr() != nullptr) {
        Pe::Manager::GetInstancePtr()->Reset();
    }
    CommandStage* stage = g_1415827e8;
    if (stage != nullptr) {
        stage->sub_14026aa80();
        quest->sub_140812670(stage->m_value928);
        stage->sub_140268580();
        stage = g_1415827e8;
        if (stage != nullptr) {
            stage->Setup(args->m_stageKind0a);
        }
    }
    for (int i = 0; i < GetPlayerCount(); i++) {
        CommandMob* mob = battle->GetPlayer(i);
        if (mob != nullptr) {
            if (((mob->m_flagsb0 & 0x10) || mob->m_objecta00->m_value0c >= 0) && !(mob->m_flags68 & 1)) {
                mob->m_objecta00->Func102810();
            }
            if (mob->m_object11a8 != nullptr) {
                mob->m_object11a8->Func11CCB0();
            }
        }
    }
    for (int i = 0; i < GetPlayerCount(); i++) {
        EventCast* cast = FindTeamCast(battle->GetPlayer(i));
        if (cast != nullptr) {
            cast->vf29(args->m_hidden04);
        }
    }
    Battle::HudCockpit* hud = battle->m_hud4a58;
    if (hud != nullptr && args->m_show08 == 1) {
        hud->SetFlags23a44(1, 0);
        HideMessage(hud, 0x5f);
    }
    Common::GameRenderPass* render = Common::GameRenderPass::GetInstancePtr();
    if (render != nullptr && render->GetGRPStateMgr() != nullptr) {
        Common::GameRenderPassState state;
        render->GetGRPStateMgr()->GetCurrentState(state);
        state.unk28 ^= 2;
        render->GetGRPStateMgr()->UpdateState(state);
    }
    if (quest->m_talk940 != nullptr) {
        CommandBattleTalk* talk = quest->m_talk940->GetBattleTalk();
        if (talk != nullptr) {
            talk->sub_1407b7940(1);
        }
    }
    quest->SetFlag(0x80, 0);
    quest->sub_1408124c0(vars->m_text.c_str(), 2, quest->GetKind(), quest->m_valuea4);
    fade->SetSubScene(0x2a);
    if (Common::SceneShaderParam::GetInstancePtr() != nullptr) {
        Common::SceneShaderParam::GetInstancePtr()->ApplyToAll(0, -1, 0);
    }
    return 1;
}

// Whether the other players are ready for the next cutscene.
int IsEventDemoBusy() {
    return !g_1415681b8->m_flow930->sub_1408066b0(0x20, 0);
}

// Whether a player is on this stage. GUESS
inline int IsAnyoneOnStage(int stage) {
    if (g_1415681b8 != nullptr && g_1415681b8->sub_14080f6b0(stage, -1)) {
        return 1;
    }
    return 0;
}
int IsPlayerOnStage(QuestScript* script, int stage) {
    return IsAnyoneOnStage(stage);
}

// A remark of a fighter for all to hear.
void SayRemark(CommandQuest* quest, CommandMob* mob, int situation, int value30, int value28, int value50) {
    if (quest->m_talk940 != nullptr && quest->m_talk940->GetCommonTalk() != nullptr) {
        quest->m_talk940->GetCommonTalk()->Say(mob, situation, value30, value28, value50);
    }
}

// Takes the loading screen away; 0 while it is still there.
inline int CloseLoadingScreen() {
    AreaChange* change = g_1415681b8->m_areaChange908;
    if (change != nullptr) {
        change->CloseLoad();
        if (!change->IsLoadSuspended()) {
            return 0;
        }
    }
    return 1;
}

// Action 6 (name, kind of loading screen as for action 58): loads the
// cutscene of this name with the actors that action 7 has collected.
int LoadDemo(QuestScript* script, EventContext* context) {
    struct Args {
        char m_name00[20];
        int m_kind14;
    };
    const Args* args = reinterpret_cast<const Args*>(GetArgs(script, context));
    EventVars* vars = context->m_vars;
    if (vars == nullptr) {
        return 1;
    }
    EventWork* work = context->m_eventWork;
    if (work == nullptr) {
        return 1;
    }
    int kind = args->m_kind14;
    int load;
    switch (kind) {
    case 1:
        load = 2;
        break;
    case 2:
        load = 0;
        break;
    default:
        load = 1;
        break;
    }
    if (g_1415681b8->m_areaChange908 == nullptr || g_1415681b8->m_areaChange908->NeedLoad(load)) {
        if (!CloseLoadingScreen()) {
            return 0;
        }
    }
    char kind_name[16];
    if (strncmp(args->m_name00, "TITLE_00", 8) != 0) {
        FadeOutForChange(script, kind, kind_name, 0, 0);
    }
    CommandBattle* battle = g_1415681c0;
    Demo::MainSystem* demo = Demo::g_1415681e0;
    CommandPlayParam param;
    param.m_path00.append(args->m_name00);
    param.m_path00.append("/");
    param.m_path00.append(args->m_name00);
    param.m_value20 = 0;
    vars->m_text.clear();
    vars->m_text.append(args->m_name00);
    demo->Finalize();
    demo->Initialize(0);
    if (g_1415681c0 != nullptr) {
        CommandCombinations* combinations = &g_1415681c0->m_combinations4dc8;
        if (combinations != nullptr) {
            combinations->BreakAll(1);
            Battle::CameraManager* camera = Battle::CameraManager::GetInstancePtr();
            if (camera != nullptr) {
                camera->EndVersus();
                camera->Update(Common::GetNominalFrameDelta());
            }
        }
    }
    CommandDemoSystem* system = reinterpret_cast<CommandDemoSystem*>(demo);
    system->CreatePlayer(param);
    for (int i = 0; i < 7; i++) {
        EventCast* cast = QmlIdToEventCast(work->m_values04[i]);
        if (cast != nullptr) {
            CommandMob* mob = GetMob(cast);
            if (mob != nullptr) {
                system->GetActor()->sub_1403722f0(i, mob);
            }
        }
    }
    system->RestartTimer();
    nt_training_qol_140092050(battle->m_local7c);
    for (int i = 0; i < GetPlayerCount(); i++) {
        CommandMob* mob = battle->GetPlayer(i);
        if (mob != nullptr) {
            mob->ClearTarget();
        }
    }
    if (battle->m_hud4a58 != nullptr) {
        battle->m_hud4a58->SetFlags23a44(1, 1);
    }
    ScriptLog(script, 0, "%s:%s", args->m_name00, kind_name);
    return 1;
}

// Action 8: starts the cutscene that action 6 has loaded. Nothing while the
// music of action 116 plays.
int StartDemo(QuestScript* script, EventContext* context) {
    if (!CloseLoadingScreen()) {
        return 0;
    }
    if (g_1415681b8->m_areaChange908 != nullptr) {
        g_1415681b8->m_areaChange908->SetLoadWait(0, 5);
    }
    CommandQuest* quest = g_1415681b8;
    if (quest->HasState(28)) {
        xv2p_DprintfPatched2("CustomBgm Enable. EventCancel!");
        return 1;
    }
    Demo::MainSystem* demo = Demo::g_1415681e0;
    if (Vfx::Manager::GetInstancePtr() != nullptr) {
        Vfx::Manager::GetInstancePtr()->Func39D0(-1);
    }
    if (Battle::Shot::Manager::GetInstancePtr() != nullptr) {
        Battle::Shot::Manager::GetInstancePtr()->PostUpdate();
    }
    if (Pe::Manager::GetInstancePtr() != nullptr) {
        Pe::Manager::GetInstancePtr()->Reset();
    }
    CommandStage* stage = g_1415827e8;
    if (stage != nullptr) {
        stage->sub_14026acd0();
        quest->sub_140812670(stage->m_value928);
    }
    if (demo->m_player18 != nullptr) {
        demo->m_player18->SetUnknown148(1);
    }
    if (Battle::CameraManager::GetInstancePtr() != nullptr) {
        Battle::CameraManager::GetInstancePtr()->AddFlags(0x200, 0.0f, 0.0f);
    }
    CommandBattle* battle = g_1415681c0;
    CommandMob* player = battle->GetLocalPlayer();
    if (player != nullptr) {
        player->ClearTarget();
    }
    if (Common::SceneShaderParam::GetInstancePtr() != nullptr) {
        Common::SceneShaderParam::GetInstancePtr()->ApplyToAll(0, -1, 0);
    }
    Battle::HudCockpit* hud = battle->m_hud4a58;
    if (hud != nullptr) {
        reinterpret_cast<CommandHudPart*>(reinterpret_cast<char*>(hud) + 0x1ba70)->sub_1401e0a00();
        HideMessage(hud, 3);
    }
    Common::GameRenderPass* render = Common::GameRenderPass::GetInstancePtr();
    if (render != nullptr) {
        Common::GameRenderPassStateMgr* states = render->GetGRPStateMgr();
        if (states != nullptr) {
            Common::GameRenderPassState state;
            states->GetCurrentState(state);
            state.unk28 |= 2;
            states->UpdateState(state);
        }
    }
    quest->SetFlag(0x80, 1);
    if (quest->m_talk940 != nullptr) {
        CommandBattleTalk* talk = quest->m_talk940->GetBattleTalk();
        if (talk != nullptr) {
            talk->sub_1407b7940(0);
        }
    }
    demo->Start();
    return 1;
}

// Actions 2 (is_in 1) and 3 (is_in 0), (seconds, colour, HUD, hidden): the
// picture comes back or goes.
int FadePicture(QuestScript* script, EventContext* context, int is_in) {
    struct Args {
        float m_seconds00;
        int m_isBlack04;
        int m_showHud08;
        int m_hidden0c;
    };
    if (!CloseLoadingScreen()) {
        return 0;
    }
    if (g_1415681b8->m_areaChange908 != nullptr) {
        g_1415681b8->m_areaChange908->SetLoadWait(0, 1);
    }
    const Args* args = reinterpret_cast<const Args*>(GetArgs(script, context));
    Common::ScrFade* fade = Common::g_141568230;
    // A little longer than asked for, so that 0 is allowed.
    fade->SetDuration(args->m_seconds00 + Common::GetNominalFrameDelta() * 0.1f);
    Common::ScrFade::Color color;
    switch (args->m_isBlack04) {
    case 0:
        color.rgba = 0xffffffff;
        break;
    default:
        color.rgba = 0xff000000;
        break;
    }
    fade->SetColor(color);
    CommandBattle* battle = g_1415681c0;
    if (battle->m_hud4a58 != nullptr) {
        battle->m_hud4a58->SetFlags23a44(1, args->m_showHud08 == 0);
    }
    fade->SetSubScene(0x2a);
    switch (is_in) {
    case 0:
        fade->StartFadeOut();
        break;
    case 1:
        fade->StartFadeIn();
        Common::Message::GetSharedTextDrawManager()->UpdateSettings(is_in, is_in);
        break;
    }
    for (int i = 0; i < GetPlayerCount(); i++) {
        EventCast* cast = FindTeamCast(battle->GetPlayer(i));
        if (cast != nullptr) {
            cast->vf29(args->m_hidden0c);
        }
    }
    return 1;
}

// Actions 54 (first_speaks 1) and 83 (0), (cast, new cast, kind of camera,
// conversation, scene): the new cast takes the place of the other one, with a
// cutscene if the player is on their stage. "eventExec_ModelChangeDemo".
int ChangeModelWithDemo(QuestScript* script, EventContext* context, int first_speaks) {
    enum { kStart = 0, kLoad = 4, kDemo = 7 };
    const QuestArg* args = GetArgs(script, context);
    CommandQuest* quest = g_1415681b8;
    if (!quest->m_flow930->sub_1408066b0(0x20, 0)) {
        xv2p_DprintfPatched2("eventExec_ModelChangeDemo wait....");
        return 0;
    }
    EventCast* leader = QmlIdToEventCast(args[0].i);
    if (leader != nullptr && !IsAnyoneOnStage(GetStage(leader))) {
        xv2p_DprintfPatched2("eventExec_ModelChangeDemo wait player....");
        return 0;
    }
    EventCommandWork* work = context->m_work;
    if (work == nullptr) {
        return 1;
    }
    CommandBattle* battle = g_1415681c0;
    EventCast* first = quest->FindCast(args[0].i);
    if (first == nullptr) {
        return 0;
    }
    EventCast* second = quest->FindCast(args[1].i);
    if (second == nullptr) {
        return 0;
    }
    if (!IsPlayerOnStage(script, GetStage(first))) {
        return 0;
    }
    int camera = args[2].i;
    int talk = args[3].i;
    int scene = args[4].i;
    switch (work->GetState()) {
    case kStart:
        if (!(second->m_flagWord2f8 & 0x40)) {
            second->vf22();
            second->m_flagWord2f8 |= 4;
            if (second->IsSpawned() && !(second->m_flagWord2fc & 0x80000)) {
                second->PlayEffect(0, 1, 0);
            }
            second->vf14(battle->m_stage6f20);
        }
        work->SetState(kLoad);
        break;
    case kLoad: {
        int present = battle->m_stage6f20;
        if (GetStage(first) == present) {
            if (second->m_flagWord2f8 & 0x10) {
                break;
            }
            EventCast* speaker = first_speaks != 0 ? first : second;
            int index = first->GetPlayerIndex();
            if (quest->m_eventDemo910 != nullptr) {
                quest->m_eventDemo910->SetActorMotion(0, index);
            }
            index = second->GetPlayerIndex();
            if (quest->m_eventDemo910 != nullptr) {
                quest->m_eventDemo910->SetActorMotion(1, index);
            }
            index = speaker->GetPlayerIndex();
            if (quest->m_eventDemo910 != nullptr) {
                GetDemo(quest)->SetTalk(index, 0, talk, scene, 1000, 1, 0);
            }
            int stage = GetStage(first);
            if (quest->m_eventDemo910 != nullptr) {
                quest->m_eventDemo910->Setup(0, scene, stage, camera, 0.0f, nullptr);
            }
            if (quest->m_eventDemo910 != nullptr) {
                quest->m_eventDemo910->Start(1, 0);
            }
        }
        work->SetState(kDemo);
        break;
    }
    case kDemo:
        if (quest->m_eventDemo910 == nullptr || !quest->m_eventDemo910->IsActive()) {
            first->vf18();
            first->m_life308 = 0.0f;
            second->JoinAlly();
            second->vf29(1);
            xv2p_DprintfPatched2("eventExec_ModelChangeDemo(Delete):Mob_ID(%d)\n", first->GetTeam());
            return 1;
        }
        break;
    }
    return 0;
}

// Action 28 (cast, scene, conversation, kind of camera): a cutscene with one
// cast who speaks, if the player is on its stage. "eventExec_PlayEToolEvent".
int PlayCastDemo(QuestScript* script, EventContext* context) {
    enum { kStart = 0, kDemo = 7 };
    const QuestArg* args = GetArgs(script, context);
    EventCommandWork* work = context->m_work;
    if (work == nullptr) {
        return 1;
    }
    CommandQuest* quest = g_1415681b8;
    CommandBattle* battle = g_1415681c0;
    if (!quest->m_flow930->sub_1408066b0(0x20, 0)) {
        xv2p_DprintfPatched2("eventExec_PlayEToolEvent wait....");
        return 0;
    }
    int id = args[0].i;
    EventCast* leader = QmlIdToEventCast(id);
    if (leader != nullptr && !IsAnyoneOnStage(GetStage(leader))) {
        xv2p_DprintfPatched2("eventExec_PlayEToolEvent wait player....");
        return 0;
    }
    switch (work->GetState()) {
    case kStart: {
        EventCast* cast = quest->FindCast(id);
        if (cast != nullptr) {
            int present = battle->m_stage6f20;
            if (GetStage(cast) != present) {
                return 1;
            }
            int scene = args[1].i;
            int talk = args[2].i;
            int camera = args[3].i;
            int index = cast->GetPlayerIndex();
            if (quest->m_eventDemo910 != nullptr) {
                quest->m_eventDemo910->SetActorMotion(0, index);
            }
            if (quest->m_eventDemo910 != nullptr) {
                quest->m_eventDemo910->SetTalkId(12);
            }
            index = cast->GetPlayerIndex();
            if (quest->m_eventDemo910 != nullptr) {
                GetDemo(quest)->SetTalk(index, 0, talk, scene, 1000, 1, 0);
            }
            int stage = GetStage(cast);
            if (quest->m_eventDemo910 != nullptr) {
                quest->m_eventDemo910->Setup(0, scene, stage, camera, 0.0f, nullptr);
            }
            if (quest->m_eventDemo910 != nullptr) {
                quest->m_eventDemo910->Start(1, 0);
            }
        }
        work->SetState(kDemo);
        break;
    }
    case kDemo:
        if (quest->m_eventDemo910 == nullptr || !quest->m_eventDemo910->IsActive()) {
            return 1;
        }
        break;
    }
    return 0;
}

// Action 30: holds the cutscene, shows the theme of the quest and waits until
// it is closed.
int ShowTheme(QuestScript* script, EventContext* context) {
    enum { kOpen = 0, kShow = 4, kWait = 7, kClose = 10 };
    EventCommandWork* work = context->m_work;
    if (work == nullptr) {
        return 1;
    }
    CommandQuest* quest = g_1415681b8;
    Demo::MainSystem* demo = Demo::g_1415681e0;
    switch (work->GetState()) {
    case kOpen:
        demo->SetPaused(1);
        if (script->m_theme20 == nullptr) {
            script->m_theme20 = new (nullptr, -1, nullptr) Menu::QTheme(1, 0, 1);
            script->m_theme20->SubmitDrawJob(0x17, 0);
            quest->SetFlag(0x1000, 1);
        }
        Battle::CameraManager::GetInstancePtr()->AddFlags(0x10, 0.0f, 0.0f);
        work->SetState(kShow);
        break;
    case kShow:
        if (script->m_theme20 != nullptr) {
            script->m_theme20->ShowSlot8();
        }
        work->SetState(kWait);
        break;
    case kWait:
        if (script->m_theme20 != nullptr && script->m_theme20->IsSuspended()) {
            work->SetState(kClose);
        }
        break;
    case kClose:
        demo->SetPaused(0);
        if (script->m_theme20 != nullptr) {
            script->m_theme20->vf12();
            if (script->m_theme20 != nullptr) {
                delete script->m_theme20;
                script->m_theme20 = nullptr;
            }
            quest->SetFlag(0x1000, 0);
        }
        Battle::CameraManager::GetInstancePtr()->RemoveFlags(0x10);
        return 1;
    }
    if (script->m_theme20 != nullptr) {
        script->m_theme20->vf09(Common::GetFrameDelta());
    }
    return 0;
}

// Actions 27, 44 and 45 for one, two and three casts: they come into the
// battle ("Trespassing"), with a title of the HUD and a cutscene if the
// player is on their stage. The gates of the stage are locked until its end.
// Arguments: the casts, then the kind of the camera, a conversation (-1 none,
// -2 a remark), for one cast the scene, then the stage (-1 or 72: the one of
// the first cast) and 1 for no title.
int AppearWithDemo(QuestScript* script, EventContext* context, int count) {
    enum { kStart = 0, kLoad = 4, kTitle = 5, kDemo = 7 };
    enum { kSceneOfTwo = 14, kSceneOfThree = 15, kStageOfCast = 72 };
    const QuestArg* args = GetArgs(script, context);
    EventCommandWork* work = context->m_work;
    if (work == nullptr) {
        return 1;
    }
    const int casts[3][3] = {
        {args[0].i, -1, -1},
        {args[0].i, args[1].i, -1},
        {args[0].i, args[1].i, args[2].i},
    };
    const int stages[3] = {args[4].i, args[4].i, args[5].i};
    const int talks[3] = {args[2].i, args[3].i, args[4].i};
    const int cameras[3] = {args[1].i, args[2].i, args[3].i};
    const int no_titles[3] = {args[5].i, args[5].i, args[6].i};
    CommandBattle* battle = g_1415681c0;
    CommandQuest* quest = g_1415681b8;
    if (!quest->m_flow930->sub_1408066b0(0x20, 0)) {
        xv2p_DprintfPatched2("eventExec_Trespassing wait....");
        return 0;
    }
    if (quest->HasState(20)) {
        xv2p_DprintfPatched2("eventExec_Trespassing wait load....");
        return 0;
    }
    int row = count - 1;
    EventCast* leader = QmlIdToEventCast(casts[row][0]);
    if (leader == nullptr) {
        xv2p_DprintfPatched2("Trespass Leader Missing!");
        return 1;
    }
    int stage = stages[row];
    if (stage == -1) {
        stage = GetStage(leader);
    }
    if (stage == kStageOfCast) {
        stage = GetStage(leader);
    }
    if (!IsPlayerOnStage(script, stage)) {
        xv2p_DprintfPatched2("eventExec_Trespassing stage player admission wait....");
        return 0;
    }
    switch (work->GetState()) {
    case kStart: {
        quest->SetFlag(0x80000, 1);
        for (int i = 0; i < count; i++) {
            EventCast* cast = QmlIdToEventCast(casts[row][i]);
            if (cast != nullptr) {
                cast->vf22();
                cast->Appear();
            }
        }
        EventCast* host = quest->GetHost();
        if (host != nullptr && stage == GetStage(host) && quest->m_areaChange908 != nullptr) {
            quest->m_areaChange908->LockGate(stage, leader->m_kind2dc == 1 ? 2 : 1);
        }
        xv2p_DprintfPatched2("EVRUN:Trespassing %d:TESP_ST_CK[%d]", 0, stage);
        work->SetState(kLoad);
        break;
    }
    case kLoad:
        for (int i = 0; i < count; i++) {
            EventCast* cast = QmlIdToEventCast(casts[row][i]);
            if (cast != nullptr && (cast->m_flagWord2f8 & 0x10)) {
                return 0;
            }
        }
        quest->sub_1408123f0();
        if (no_titles[row] != 1 && battle->m_hud4a58 != nullptr) {
            GetTitle(battle->m_hud4a58)->Start(leader->m_kind2dc != 1);
        }
        xv2p_DprintfPatched2("EVRUN:Trespassing :TESP_ST_LOAD");
        work->SetState(kTitle);
        break;
    case kTitle: {
        if (battle->m_hud4a58 != nullptr && GetTitle(battle->m_hud4a58)->IsRunning()) {
            break;
        }
        int present = battle->m_stage6f20;
        if (GetStage(leader) == present) {
            int scene = args[3].i;
            if (count == 2) {
                scene = kSceneOfTwo;
            }
            if (count == 3) {
                scene = kSceneOfThree;
            }
            for (int i = 0; i < count; i++) {
                EventCast* cast = QmlIdToEventCast(casts[row][i]);
                if (cast != nullptr) {
                    int index = cast->GetPlayerIndex();
                    if (quest->m_eventDemo910 != nullptr) {
                        quest->m_eventDemo910->SetActorMotion(i, index);
                    }
                }
            }
            int talk = talks[row];
            if (talk >= 0) {
                int index = leader->GetPlayerIndex();
                if (quest->m_eventDemo910 != nullptr) {
                    GetDemo(quest)->SetTalk(index, 0, talk, scene, 1000, 1, 0);
                }
            } else if (talk == -2) {
                if (leader->m_flagWord2fc & 0x1000000) {
                    SayRemark(quest, GetMob(leader), 15, 0, scene, 0);
                } else {
                    SayRemark(quest, GetMob(leader), 14, 0, scene, 0);
                }
            }
            int place = GetStage(leader);
            if (quest->m_eventDemo910 != nullptr) {
                quest->m_eventDemo910->Setup(0, scene, place, cameras[row], 0.0f, nullptr);
            }
            if (quest->m_eventDemo910 != nullptr) {
                quest->m_eventDemo910->Start(0, 0);
            }
        }
        xv2p_DprintfPatched2("EVRUN:Trespassing :TESP_ST_HUD_WAIT");
        work->SetState(kDemo);
        break;
    }
    case kDemo: {
        if (quest->m_eventDemo910 != nullptr && quest->m_eventDemo910->IsActive()) {
            break;
        }
        for (int i = 0; i < count; i++) {
            EventCast* cast = QmlIdToEventCast(casts[row][i]);
            if (cast != nullptr && cast->vf67()) {
                cast->JoinAlly();
            }
        }
        EventCast* host = quest->GetHost();
        if (host != nullptr && stage == GetStage(host) && quest->m_areaChange908 != nullptr) {
            quest->m_areaChange908->UnlockGate(stage);
        }
        quest->SetFlag(0x80000, 0);
        return 1;
    }
    }
    return 0;
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
