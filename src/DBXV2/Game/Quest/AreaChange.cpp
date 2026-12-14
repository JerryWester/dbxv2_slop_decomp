#include "Game/Quest/AreaChange.h"
#include "Game/Quest/Event/ChangeGate.h"
#include "Game/Quest/Event/ChangeFade.h"
#include "Game/Quest/Event/ChangeFadeBlow.h"
#include "Game/Quest/Event/ChangeRecovery.h"
#include "Game/Quest/Event/ChangeView.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/FrameTiming.h"
#include "Eva/EmMath.h"

#include <algorithm>

void xv2p_DprintfPatched2(const char* format, ...);  // debug print

namespace XG {
namespace Game {
namespace Quest {

// GUESS: names. The battle camera, its shake flags and its per-screen view.
struct GateCameraView {
    virtual void vf00() = 0;
    virtual void Reset() = 0;  // [1]
};
struct GateCamera {
    void SetFlags(int flags, float a, float b);  // sub_1400b8b30
    void ClearFlags(int flags);                  // sub_1400b8d30
    GateCameraView* GetView(int screen);         // sub_1400b9ec0
};
extern GateCamera* g_14157f168;

// GUESS: names. The damage records kept per character, the menu input lock,
// the number of players and the effect player (see Vfx/TtlVfxUtil).
struct AreaDamageTable {
    void Reset(int id);  // sub_1407fa4d0
};
extern AreaDamageTable* g_14157f958;

struct AreaInputLock {
    void Set(int flag, int on);  // sub_1402cc1a0
};
AreaInputLock* GetInputLock();  // sub_1402cc2d0

int GetPlayerCount();  // sub_140815fa0
int IsQuestActive();   // sub_140816c90

struct AreaVfxParam {
    AreaVfxParam()
        : m_id(0),
          m_owner(nullptr),
          m_pos(Eva::EmMathConst::vW),
          m_up(Eva::EmMathConst::vY),
          m_dir(Eva::EmMathConst::vW),
          m_scale(Eva::EmMathConst::vOne),
          m_unk50(0),
          m_unk54(0.0f),
          m_unk58(0),
          m_unk5c(0),
          m_unk60(0),
          m_unk64(-1),
          m_unk68(0),
          m_unk70(0.0f, 0.0f, 0.0f, 0.0f) {}

    int m_id;
    int m_pad04;
    void* m_owner;
    Eva::EmVector m_pos;
    Eva::EmVector m_up;
    Eva::EmVector m_dir;
    Eva::EmVector m_scale;
    int m_unk50;
    float m_unk54;
    unsigned short m_unk58;
    unsigned short m_pad5a;
    int m_unk5c;
    int m_unk60;
    int m_unk64;
    int m_unk68;
    int m_pad6c;
    Eva::EmVector m_unk70;
};
struct AreaVfxManager {
    void Play(const AreaVfxParam* param, int group, int sub_id, int stop_flag, int a5, int a6);  // 0x140965080
};
extern AreaVfxManager* g_141568368;

// GUESS: names. The save data (which areas the player has unlocked) behind
// the change effect choice.
struct AreaIdList {
    int ids[5];
};
struct AreaUnlocks {
    void Get(AreaIdList* out);  // sub_1403b09a0
};
extern AreaUnlocks* g_141585218;
struct AreaSaveSlot {
    int Check(int index);  // sub_140850b40
};
struct AreaSaveRoot {
    AreaSaveSlot* GetSlot();  // sub_140828ce0
};
struct AreaSave {
    int IsUnlocked(int index);  // sub_140834740
    int IsVisited(int index);   // sub_1408347a0
};
extern AreaSaveRoot* g_141568310;
AreaSave* GetAreaSave(AreaSaveRoot* root);  // ICF 0x14004b9b0
int GetAreaCount();                         // sub_1403b0880
void GetAreaIds(AreaIdList* out, int index, int kind);  // sub_1403b0890

namespace {

// GUESS: an inlined helper. Whether the field allows an area change now.
inline bool CanChangeArea() {
    ChangeBattleSystem* system = g_1415681c0;
    ChangeField* field = system->m_field4a58;
    if (system->m_object4a80 == nullptr || system->m_object4a80->m_state34 == 1) {
        return false;
    }
    if (field->m_lock1b4a8.IsBusy()) {
        return false;
    }
    if (field->m_lock1b4a8.IsPending()) {
        return false;
    }
    ChangeQuestSystem* quest = g_1415681b8;
    if (quest->TestFlag(19)) {
        return false;
    }
    if (quest->TestFlag(20)) {
        return false;
    }
    return true;
}

}  // namespace

void AreaChange::LoadAreaChange::vf11(Eva::EmDrawContext* context) {
    if (m_hold250 != 0 || !IsSuspended()) {
        Common::OggyBase::vf11(context);
    }
}

AreaChange::AreaChange() {
    m_current08 = nullptr;
    m_gate10 = nullptr;
    m_fade18 = nullptr;
    m_blow20 = nullptr;
    m_recovery28 = nullptr;
    m_load50 = nullptr;
    m_state58 = kIdle;
    m_flags5c = 0;
    m_waitIn60 = 0;
    m_waitOut64 = 0;
    m_effect68 = -1;
    m_target6c = -1;
    m_gate10 = new (nullptr, -1, nullptr) Event::ChangeGate();
    m_events30[0] = m_gate10;
    m_fade18 = new (nullptr, -1, nullptr) Event::ChangeFade();
    m_events30[1] = m_fade18;
    m_blow20 = new (nullptr, -1, nullptr) Event::ChangeFadeBlow();
    m_events30[2] = m_blow20;
    m_recovery28 = new (nullptr, -1, nullptr) Event::ChangeRecovery();
    m_events30[3] = m_recovery28;
}

void AreaChange::OpenLoad(int kind, int flag8, int flag10) {
    if (m_load50 == nullptr || m_load50->GetKind() != kind || m_load50->TestFlags(1)) {
        if (m_load50 != nullptr) {
            delete m_load50;
            m_load50 = nullptr;
        }
        m_load50 = new (nullptr, -1, nullptr) LoadAreaChange(kind);
        m_load50->SetFlags(8, flag8);
        m_load50->SetFlags(0x10, flag10);
    }
    m_load50->m_hold250 = 0;
    m_flags5c &= ~4u;
}

void AreaChange::SetLoadWait(int in, int out) {
    if (m_load50 == nullptr) {
        return;
    }
    if (in >= 0 && (m_waitIn60 <= 0 || m_waitIn60 > in)) {
        m_waitIn60 = in <= 60 ? in : 60;
    }
    if (out >= 0 && (m_waitOut64 <= 0 || m_waitOut64 > out)) {
        m_waitOut64 = out <= 60 ? out : 60;
    }
    m_flags5c |= 4;
}

void AreaChange::LockGate(short gate, int mode) {
    if (m_gate10 != nullptr) {
        m_gate10->Lock(gate, mode);
    }
}

void AreaChange::UnlockGate(short gate) {
    if (m_gate10 != nullptr) {
        m_gate10->Unlock(gate);
    }
}

int AreaChange::Begin(int target, int force) {
    ChangeBattleSystem* battle = g_1415681c0;
    ChangeQuestSystem* quest = g_1415681b8;
    ChangeArea* area = battle->m_area4a68;
    ChangeChara* player = battle->GetLocalChara();
    if (player != nullptr && area != nullptr && m_current08 != nullptr &&
        (m_current08->vf02(player, target) || force)) {
        area->m_target92c = target;
        quest->m_session930->Notify(0x20, 1, 1);
        xv2p_DprintfPatched2("Area Change STATE_IN_START");
        player->m_flags78 |= 0x300;
        g_14157f168->SetFlags(2, 0.0f, 0.0f);
        if (battle->m_field4a58 != nullptr) {
            battle->m_field4a58->m_fade1ba70.Start();
            player->BeginChange();
        }
        return 1;
    }
    return 0;
}

int AreaChange::IsChanging() {
    if (m_current08 == nullptr) {
        return 0;
    }
    return m_state58 == kInEnd || m_state58 == kOutEnd;
}

int AreaChange::IsInEnd() {
    return m_state58 == kInEnd;
}

int AreaChange::IsLoadSuspended() {
    if (m_load50 != nullptr) {
        return m_load50->IsSuspended();
    }
    return 1;
}

int AreaChange::IsGateOpen(int stage, int target) {
    if (m_gate10 != nullptr) {
        return m_gate10->IsGateOpen(stage, target);
    }
    return 0;
}

int AreaChange::NeedLoad(int kind) {
    if (m_load50 != nullptr && m_load50->GetKind() == kind && !m_load50->TestFlags(1)) {
        return 0;
    }
    return 1;
}

void AreaChange::StartOut() {
    ChangeBattleSystem* battle = g_1415681c0;
    ChangeQuestSystem* quest = g_1415681b8;
    ChangeChara* player = battle->GetLocalChara();
    if (player != nullptr) {
        player->Stop(0);
        player->m_flags78 |= 0x300;
        player->SetControl(0);
        player->m_gate1fd0.Clear();
        player->EndChange();
    }
    g_14157f168->ClearFlags(2);
    xv2p_DprintfPatched2("Area Change STATE_OUT_START");
    quest->m_session930->Notify(0x20, 0, 1);
    if (quest->m_map960 != nullptr) {
        quest->m_map960->Reset();
    }
    if (g_14157f168 != nullptr) {
        GateCameraView* view = g_14157f168->GetView(0);
        if (view != nullptr) {
            view->Reset();
        }
    }
    ChangeLobby* lobby = battle->GetLobby();
    if (lobby == nullptr || lobby->GetState() == -1) {
        if (battle->m_field4a58 != nullptr) {
            battle->m_field4a58->PlaySe(0x5f);
        }
    }

    // Show the characters in the new area and hide the others.
    ChangeBattleSystem* system = g_1415681c0;
    if (system == nullptr) {
        return;
    }
    ChangeQuestSystem* casts = g_1415681b8;
    if (casts == nullptr || casts->m_session930->IsOffline()) {
        return;
    }
    for (int i = 0; i < casts->GetCastCount(); i++) {
        ChangeQuestCast* cast = casts->GetCast(i);
        if (cast == nullptr || cast->m_removed358 != 0 || system->m_local7c.GetIndex() == 0) {
            continue;
        }
        ChangeChara* chara;
        if (cast->m_flags2fc & 0x1000000) {
            chara = cast->GetChara();
        } else {
            chara = casts->FindChara(cast->GetTeam());
        }
        if (chara == nullptr) {
            continue;
        }
        switch (chara->GetLife()) {
        case 1:
        case 3:
            continue;
        }
        int stage = system->m_stage6f20;
        if (cast->GetStage() == stage) {
            if (chara->IsStopped()) {
                chara->Stop(0);
            }
        } else if (!chara->IsStopped()) {
            chara->Halt();
        }
    }
}

void AreaChange::SetupFade(int player, int value, const char* name, int kind, int type, float fade_out,
                           float fade_in, int skill, int motion) {
    Event::ChangeFade* fade;
    if (static_cast<unsigned int>(type) > 3) {
        type = 0;
    }
    switch (kind) {
    case 1:
        fade = m_fade18;
        break;
    case 2:
        fade = m_blow20;
        break;
    case 3:
        // GUESS: ChangeRecovery declares the same slot 14 (Setup) as ChangeFade.
        fade = reinterpret_cast<Event::ChangeFade*>(m_recovery28);
        break;
    default:
        return;
    }
    if (fade != nullptr) {
        fade->Setup(player, value, name, type, fade_out, fade_in, skill, motion);
    }
}

void AreaChange::PlayEffect(int stop) {
    int effect;
    if (stop == 0) {
        int unlocked = 0;
        if (g_141568310->GetSlot() != nullptr && g_141568310->GetSlot()->Check(1) == 1) {
            AreaIdList list;
            g_141585218->Get(&list);
            for (int* id = list.ids; id != list.ids + 5; ++id) {
                if (*id == -1) {
                    goto chosen;
                }
            }
            unlocked = 1;
        } else {
            for (int i = 0; i < GetAreaCount(); i++) {
                AreaSave* save = GetAreaSave(g_141568310);
                if (save != nullptr && save->IsUnlocked(i) && save->IsVisited(i)) {
                    AreaIdList list;
                    GetAreaIds(&list, i, -1);
                    if (list.ids[0] != 0) {
                        unlocked = 1;
                        break;
                    }
                }
            }
        }
    chosen:
        effect = unlocked ? 0x3ed : 0x3e8;
        m_effect68 = effect;
    } else {
        effect = m_effect68;
    }
    if (effect >= 0) {
        AreaVfxParam param;
        param.m_id = effect;
        param.m_unk58 = 1;
        g_141568368->Play(&param, 0, 0, stop != 0, -1, -1);
    }
}

void AreaChange::CloseLoad() {
    if (m_load50 != nullptr) {
        m_load50->Menu::Load::vf21();
    }
}

void AreaChange::Update() {
    if (m_load50 != nullptr) {
        Job::ISection* section = Common::JobManager::GetInstancePtr()->GetSection(0x17);
        m_load50->vf09(Common::GetFrameDelta());
        if (section != nullptr) {
            m_load50->SubmitDraw(section);
        }
    }
    if (m_load50 != nullptr && (m_flags5c & 4)) {
        m_load50->m_hold250 = m_waitOut64 > 0;
        int in = m_waitIn60;
        int next = in - 1;
        if (next < 0) {
            next = 0;
        }
        if (next > 60) {
            next = 60;
        }
        m_waitIn60 = next;
        if (in <= 0) {
            m_load50->Menu::Load::vf21();
            if (m_load50->IsSuspended()) {
                int out = m_waitOut64;
                next = out - 1;
                if (next < 0) {
                    next = 0;
                }
                if (next > 60) {
                    next = 60;
                }
                m_waitOut64 = next;
                if (out <= 0) {
                    if (m_load50 != nullptr) {
                        delete m_load50;
                        m_load50 = nullptr;
                    }
                    m_flags5c &= ~4u;
                    GetInputLock()->Set(8, 1);
                }
            }
        }
    }

    if (!IsQuestActive()) {
        return;
    }
    ChangeBattleSystem* battle = g_1415681c0;
    if (battle == nullptr) {
        return;
    }
    ChangeChara* player = battle->GetLocalChara();
    if (player == nullptr) {
        return;
    }

    switch (m_state58) {
    case kIdle:
        if (m_current08 == nullptr) {
            if (!CanChangeArea()) {
                break;
            }
            int i = 0;
            for (;;) {
                if (m_events30[i] != nullptr && m_events30[i]->vf01(player)) {
                    break;
                }
                i++;
                if (i >= 4) {
                    goto done;
                }
            }
            m_current08 = m_events30[i];
            int target = m_events30[i]->vf03(player);
            if (target == -1) {
                break;
            }
            if (battle->IsVersus()) {
                ChangeBattleSystem* current = g_1415681c0;
                ChangeArea* area = current->m_area4a68;
                ChangeChara* local = current->GetPlayer(current->m_local7c.GetIndex());
                if (local != nullptr && area != nullptr && m_current08 != nullptr &&
                    m_current08->vf02(local, target) && m_current08 != nullptr &&
                    battle->m_netd5e0.Request(m_current08->vf13(), player, target)) {
                    m_target6c = target;
                    m_state58 = kWaitNet;
                    break;
                }
                if (m_current08 != nullptr) {
                    m_current08->vf12();
                    m_current08 = nullptr;
                }
                break;
            }
            if (!Begin(target, 0)) {
                if (m_current08 != nullptr) {
                    m_current08->vf12();
                    m_current08 = nullptr;
                }
                break;
            }
            if (m_current08 != nullptr) {
                m_current08->vf04(player);
                m_state58 = kInStart;
            }
        }
        break;
    case kWaitNet:
        if (battle->IsVersus()) {
            switch (battle->m_netd5e0.GetResult(player->m_player44)) {
            case 2:
                if (m_current08 != nullptr) {
                    if (Begin(m_target6c, 0)) {
                        m_current08->vf04(player);
                        m_state58 = kInStart;
                        break;
                    }
                    if (m_current08 != nullptr) {
                        m_current08->vf12();
                        m_current08 = nullptr;
                    }
                }
                battle->m_netd5e0.Request(3, player, battle->m_area4a68->m_area928);
                m_state58 = kIdle;
                break;
            case 3:
                if (m_current08 != nullptr) {
                    m_current08->vf12();
                    m_current08 = nullptr;
                }
                m_state58 = kIdle;
                break;
            }
            break;
        }
        m_current08->vf04(player);
        m_state58 = kInStart;
        break;
    case kInStart:
        if (m_current08 != nullptr && m_current08->vf05(player)) {
            m_state58 = kInEnd;
        }
        break;
    case kInEnd: {
        ChangeBattleSystem* system = g_1415681c0;
        if (system != nullptr) {
            ChangeQuestSystem* quest = g_1415681b8;
            system->ResetArea();
            ChangeBattleSystem* players = g_1415681c0;
            if (players != nullptr) {
                for (int i = 0; i < GetPlayerCount(); i++) {
                    ChangeChara* chara = players->GetPlayer(i);
                    if (chara != nullptr && chara->m_aia00 != nullptr) {
                        chara->m_aia00->Stop();
                    }
                }
            }
            g_14157f958->Reset(player->m_id2300);
            player->SetSkill(1);
            ChangeArea* area = system->m_area4a68;
            if (area != nullptr) {
                xv2p_DprintfPatched2("Area Change STATE_IN_END");
                int from = area->m_area928;
                system->m_area6f24 = from;
                int to = area->m_target92c;
                if (quest->m_map960 != nullptr) {
                    quest->m_map960->SetArea(from, to);
                }
                system->m_stage6f20 = to;
                int local = system->m_local7c.GetIndex();
                ChangeQuestChara* chara =
                    FindQuestChara(static_cast<unsigned int>(local) >= 14 ? nullptr : system->m_players3a58[local]);
                if (chara != nullptr) {
                    chara->SetStage(system->m_stage6f20);
                }
                int change = 0;
                if (m_current08 != nullptr) {
                    change = m_current08->vf07();
                }
                system->SetChangeKind(change);
                xv2p_DprintfPatched2("AreaChange%d->%d", system->m_area6f24, to);
            }
            player->Halt();
        }
        int kind = 0;
        if (m_current08 != nullptr) {
            kind = m_current08->vf08();
        }
        OpenLoad(kind, 0, 1);
        m_state58 = kLoad;
        break;
    }
    case kLoad:
        if (battle->m_loading6f28 != 0) {
            if (m_current08 != nullptr) {
                m_current08->vf09();
            }
            m_state58 = kLoading;
        }
        break;
    case kLoading:
        if (battle->m_loading6f28 == 0) {
            m_state58 = kOutStart;
        }
        break;
    case kOutStart:
        if (m_load50 != nullptr && !m_load50->IsSuspended()) {
            CloseLoad();
            break;
        }
        if (m_load50 != nullptr) {
            m_flags5c |= 4;
        }
        StartOut();
        if (m_current08 != nullptr) {
            m_current08->vf10(player);
            if (g_1415681c0 != nullptr && g_1415681c0->IsVersus() && g_1415681b8 != nullptr) {
                ChangeQuestObject* object = g_1415681b8->FindObject(player->m_id2300);
                if (object != nullptr) {
                    object->SetPosition(player->GetPos(), player->GetDir());
                    object->SetVisible(1);
                }
            }
        }
        player->SetControl(0);
        m_state58 = kOutEnd;
        break;
    case kOutEnd:
        if (m_current08 != nullptr && !m_current08->vf11(player)) {
            break;
        }
        xv2p_DprintfPatched2("Area Change STATE_OUT_END");
        player->m_flags78 &= ~0x301u;
        player->SetControl(1);
        if (m_current08 != nullptr) {
            if (m_current08->vf06()) {
                player->SetSkill(1);
            }
            m_current08->vf12();
        }
        m_state58 = kIdle;
        m_current08 = nullptr;
        break;
    }
done:
    g_1415681b8->SetFlag(0x80000, 0);
    g_1415681b8->SetFlag(0x100000, 0);
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
