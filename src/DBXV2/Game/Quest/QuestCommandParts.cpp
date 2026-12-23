// The commands of the quest scripts that have a function of their own. The two
// switches are in QuestCommands.cpp.
#include "Game/Quest/QuestCommandViews.h"

#include "Game/Battle/CameraManager.h"
#include "Game/Battle/Shot/Manager.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/Message/TextDrawManager.h"
#include "Game/Common/SceneShaderParam.h"
#include "Game/Pe/Manager.h"
#include "Game/Vfx/Manager.h"

namespace XG {
namespace Game {
namespace Quest {

// The stage of the battle (dat_1415827e8). GUESS: names.
struct CommandStage {
    void sub_140268580();
    void Setup(int kind);  // 0x140268590, sets up the map and the gates
    void sub_14026aa80();

    unsigned char m_unknown000[0x928];
    int m_value928;
};
extern CommandStage* g_1415827e8;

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

}  // namespace Quest
}  // namespace Game
}  // namespace XG
