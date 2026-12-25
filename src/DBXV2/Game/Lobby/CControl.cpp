#include "Game/Lobby/ILobbyChara.h"

#include "Game/Lobby/CControl.h"

#include "Eva/EmCamera.h"
#include "Eva/EmDrawContext.h"
#include "GE/Device.h"
#include "Game/Common/Chara.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/LightingInterface.h"
#include "Game/Common/Scene.h"
#include "Game/Lobby/CConfig.h"
#include "Game/Lobby/CDataManager.h"
#include "Game/Lobby/CLobbyFrame.h"
#include "Game/Lobby/CLobbyObjNameView.h"
#include "Game/Lobby/CLobbyTextLogView.h"
#include "Game/Lobby/CLobbyTutorial.h"
#include "Game/Lobby/CMap.h"
#include "Game/Lobby/CRenderPass.h"
#include "Game/Lobby/CameraManager.h"
#include "Game/Lobby/FesTVManager.h"
#include "Game/Lobby/LobbyButtonGuide.h"
#include "Game/Lobby/LobbyTVManager.h"
#include "Game/Lobby/VfxManager.h"
#include "Game/Menu/OggyBase.h"
#include "Game/Sprite/System.h"
#include "Job/Functor.h"

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;
extern template class RENDERPASS_API Singleton<Game::Common::LightingInterface>;
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;

namespace Job {
inline void Helper::Remove(HandlePrefix* handle) {
    handle->Detach();
    m_jobs.remove(handle);
}
}  // namespace Job

namespace Game {
namespace ContontoTV {
class MainSystem {
public:
    int sub_1402f9fe0();  // 0x1402f9fe0, not reviewed
};
}  // namespace ContontoTV
extern ContontoTV::MainSystem* g_1415681e8;

namespace Lobby {

extern ILobbyChara* g_1415851d8;  // the character of the player
void sub_1402f9930();             // 0x1402f9930, not reviewed, makes the object of g_1415851d8
void sub_1403d2cd0();             // 0x1403d2cd0, not reviewed, makes the object of CLobbyTextLogView
extern int g_1414b83f0;           // the number of the map to start with, -1: none

// The headers of these cannot be used together with ILobbyChara.h, so only what is used here is declared.
class ILobbyObject {
public:
    int* GetUnk2f8();  // 0x1404aaac0, a float with the distance here
};

class CLobbyBGObject {
public:
    void sub_14017ab20(int value);  // 0x14017ab20 (folded) sets a word
};

struct LobbyBGObjectEntry {
    int m_unk00;
    std::string m_unk08;
    int m_map_id;  // +0x28
    std::string m_name30;
    std::string m_unk50;
    std::string m_unk70;
    int m_unk90;
    std::string m_unk98;
};

class CLobbyBgObjManager : public CSingleton<CLobbyBgObjManager> {
public:
    CLobbyBgObjManager();                       // 0x140484e50
    int Find(const LobbyBGObjectEntry* entry);  // 0x1404850f0
    CLobbyBGObject* Get(unsigned int id) const { return m_objects.Get(id); }

private:
    Utility::CDataManager<CLobbyBGObject> m_objects;  // +0x08
};

class CLobbyCharaManager {
public:
    static CLobbyCharaManager* GetInstance();        // 0x1403bc240
    void sub_140497ee0();                            // 0x140497ee0, not reviewed
    ILobbyChara* sub_140498c20(unsigned int index);  // 0x140498c20 a character of the draw list
    unsigned int sub_140498c30();                    // 0x140498c30 the length of the draw list
};

// 0x1403cc3f0 is not reviewed.
class CDraw2DBillBoardOnWorld : public CSingleton<CDraw2DBillBoardOnWorld> {
public:
    static CDraw2DBillBoardOnWorld* GetInstance();  // 0x1403d4ae0
    void sub_1403cc3f0(Eva::EmDrawContext* context, const Eva::EmMatrix& view, const Eva::EmMatrix& projection,
                       float width, float height);
};

// The menus of the lobby, only with the method that draws them. Where RTTI does not connect the global
// with the class, the name is a GUESS from the place of the method.
class CLobbySetupMatchingMenu : public CSingleton<CLobbySetupMatchingMenu> {
public:
    void Draw(Eva::EmDrawContext* context);  // 0x140433a50
};
class CLobbyShopMenu : public CSingleton<CLobbyShopMenu> {
public:
    void Draw(Eva::EmDrawContext* context);  // 0x140440b40
    int IsInFront() const { return m_unk58; }

private:
    unsigned char m_pad08[0x50];
    int m_unk58;  // +0x58, GUESS: whether it is drawn over the other menus
};
class CLobbyPartyMenu : public CSingleton<CLobbyPartyMenu> {
public:
    void Draw(Eva::EmDrawContext* context);  // 0x14040bce0
};
class CLobbyPartyMenuPrivate : public CSingleton<CLobbyPartyMenuPrivate> {
public:
    void Draw(Eva::EmDrawContext* context);  // 0x14040c990
};
class CLobbyPresentMenu : public CSingleton<CLobbyPresentMenu> {
public:
    void Draw(Eva::EmDrawContext* context);  // 0x1404102c0 (folded)
};
class CLobbyDuelSetting : public CSingleton<CLobbyDuelSetting> {
public:
    void Draw(Eva::EmDrawContext* context);  // 0x1403ec440
};
class CLobbyLeaderBoardMenu : public CSingleton<CLobbyLeaderBoardMenu> {
public:
    void Draw(Eva::EmDrawContext* context);  // 0x1403f1aa0
};
class CLobbyGenericMenu : public CSingleton<CLobbyGenericMenu> {
public:
    void Draw(Eva::EmDrawContext* context);  // 0x1403f13e0
};
class CLobbyMultipleChoiceMenu : public CSingleton<CLobbyMultipleChoiceMenu> {
public:
    void Draw(Eva::EmDrawContext* context);  // 0x140400980
};
class LobbyPhotoArt : public CSingleton<LobbyPhotoArt> {
public:
    void Draw(Eva::EmDrawContext* context);  // 0x14040d280
};
class CLobbySetupVoteMenu : public CSingleton<CLobbySetupVoteMenu> {
public:
    void Draw(Eva::EmDrawContext* context);  // 0x14001f580 (folded) does nothing
};
class CLobbyFesFriendshipGaugeMenu : public CSingleton<CLobbyFesFriendshipGaugeMenu> {
public:
    virtual void vf01(float elapsed);
    virtual void Draw(Eva::EmDrawContext* context);
};
class CLobbyCheFriendshipGaugeMenu : public CSingleton<CLobbyCheFriendshipGaugeMenu> {
public:
    virtual void vf01(float elapsed);
    virtual void Draw(Eva::EmDrawContext* context);
};
// The class behind the global 0x141588698 is not known.
class LobbyMenu8698 : public CSingleton<LobbyMenu8698> {
public:
    void Draw(Eva::EmDrawContext* context);  // 0x1404102c0 (folded)
};

template void CLobbyCtrlProc<CControl>::SetStep(int step, CProc<CControl>::ProcFunc func);  // 0x1403e3a00

namespace {

inline Eva::EmDrawContext* GetContext(Job::HandlePrefix* job) {
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    return draw->GetContext(job->GetContextId());
}

inline void SetPriorityScene(Eva::EmGeDeviceContext* device, int scene) {
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(scene));
}

inline void SetPriorityPass(Eva::EmGeDeviceContext* device, int pass) {
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(pass));
}

inline void SetCullMode(Eva::EmGeDeviceContext* device, int mode) {
    device->SetCullMode(static_cast<Eva::EmCullMode>(mode));
}

template <class T>
inline void DrawIfExists(Eva::EmDrawContext* context) {
    if (T::s_instance != nullptr) {
        T::s_instance->Draw(context);
    }
}

inline void DrawMenu(Common::OggyBase* menu, Eva::EmDrawContext* context) {
    if (menu != nullptr) {
        menu->vf11(context);
    }
}

}  // namespace

inline void CControl::QueueJob(int section, void (CControl::*callback)(Job::HandlePrefix*), void* target) {
    MonitorLock lock(m_monitor);
    RegisterJob(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(section)), this,
                callback, target);
}

void CControl::FinishJob(Job::HandlePrefix* job) {
    MonitorLock lock(m_monitor);
    Remove(job);
}

void CControl::QueueDrawJobs() {
    QueueJob(0x17, &CControl::DrawUnk178Job, nullptr);
    if (m_unk1a8 != 1) {
        QueueJob(0x15, &CControl::DrawMapEffectsJob, nullptr);
        QueueJob(0x15, &CControl::RenderJob, nullptr);
        QueueJob(0x15, &CControl::QueueHudJob, nullptr);
        QueueJob(0x16, &CControl::DrawMapJob, nullptr);
        QueueJob(0x18, &CControl::FinishRenderMainJob, nullptr);
    }
}

void CControl::UpdateFront() {
    if (Common::IsLastFrameworkFrame() && m_front220 != nullptr) {
        const float elapsed = Common::GetFrameDelta();
        m_front220->vf09(elapsed);
        QueueJob(0x17, &CControl::DrawFrontJob, nullptr);
    }
}

int CControl::GetMapKind() {
    int id = -1;
    if (CMap::HasInstance()) {
        id = CMap::s_instance->GetUnk374();
        if (id == -1) {
            id = CMap::GetInstance()->GetMapId();
        }
    }
    if (id == -1) {
        id = g_1414b83f0;
        if (id == -1) {
            id = 1;
        }
    }
    int kind = 0;
    switch (id) {
    case 13:
        kind = 6;
        break;
    case 14:
        kind = 7;
        break;
    case 15:
        kind = 11;
        break;
    }
    return kind;
}

void CControl::DrawFrontJob(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    SetPriorityScene(device, 3);
    device->SetPrioritySubScene(0x2b);
    SetPriorityPass(device, 0xd);
    device->SetPriorityUser(0x65);
    device->ApplyPriority();
    SetCullMode(device, 0);
    CLobbyFrame::GetInstance()->Draw(context);
    device->SetPriorityUser(0x66);
    device->ApplyPriority();
    DrawMenu(m_front218, context);
    if (m_front220 != nullptr && m_front220->vf07()) {
        m_front220->vf11(context);
    }
    SetCullMode(device, 2);
    device->PopPriority();
    FinishJob(job);
}

// Not exact: the game keeps 0 in a register while it makes the singletons.
void CControl::DrawBillBoardsJob(Job::HandlePrefix* job) {
    int is_shown = 0;
    switch (m_step) {
    case 2:
    case 3:
        is_shown = 1;
        break;
    case 0x1c:
        is_shown = IsLobbyShown();
        break;
    case 0x1d:
        is_shown = g_1415681e8 == nullptr || !g_1415681e8->sub_1402f9fe0();
        break;
    }
    if (is_shown) {
        Eva::EmDrawContext* context = GetContext(job);
        Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
        device->PushPriority();
        device->SetPrioritySubScene(0x3b);
        SetPriorityPass(device, 6);
        device->ApplyPriority();
        const float scale = CConfig::GetInstance()->GetUnk2c();
        CDraw2DBillBoardOnWorld::GetInstance()->sub_1403cc3f0(
            context, CameraManager::GetInstance()->GetCamera()->GetViewMatrix(),
            CameraManager::GetInstance()->GetCamera()->GetProjectionMatrix(), scale * 0.4f, scale * 12.0f);
        device->PopPriority();
    }
    FinishJob(job);
}

void CControl::DrawUnk178Job(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    SetPriorityScene(device, 3);
    device->SetPrioritySubScene(0x2b);
    SetPriorityPass(device, 0xd);
    device->SetPriorityUser(0xc8);
    device->ApplyPriority();
    SetCullMode(device, 0);
    if (m_menu178 != nullptr && m_menu178->vf07()) {
        m_menu178->vf11(context);
    }
    SetCullMode(device, 2);
    device->PopPriority();
    FinishJob(job);
}

void CControl::QueueHudJob(Job::HandlePrefix* job) {
    CMap::GetInstance()->sub_1403f5ed0(job);
    if (CConfig::GetInstance()->m_unk128) {
        QueueJob(0x17, &CControl::DrawBillBoardsJob, nullptr);
        QueueJob(0x17, &CControl::DrawNamesJob, nullptr);
    }
    QueueJob(0x17, &CControl::DrawHudJob, nullptr);
    QueueJob(0x17, &CControl::DrawFrontJob, nullptr);
    FinishJob(job);
}

void CControl::DrawCharaJob(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPrioritySubScene(0x1c);
    SetPriorityPass(device, 0);
    device->ApplyPriority();
    ILobbyChara* chara = static_cast<ILobbyChara*>(job->GetTarget());
    {
        const Eva::EmVector position = chara->m_position7f0;
        Common::LightingInterface::GetInstancePtr()->Apply(context, 0, position, 0, 0);
    }
    chara->vf35(context);
    device->PopPriority();
    FinishJob(job);
}

void CControl::DrawNamesJob(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    SetPriorityScene(device, 3);
    device->SetPrioritySubScene(0x2b);
    SetPriorityPass(device, 0xd);
    device->SetPriorityUser(0);
    device->ApplyPriority();
    SetCullMode(device, 0);
    int is_lobby_shown = 0;
    if (m_step == 0x1c && IsLobbyShown()) {
        is_lobby_shown = 1;
    }
    switch (m_step) {
    case 2:
    case 4:
        CLobbyObjNameView::GetInstance()->Draw(context);
        break;
    case 0x1c:
        if (is_lobby_shown) {
            CLobbyObjNameView::GetInstance()->Draw(context);
        }
        break;
    }
    if (m_step == 2 || (m_step == 0x1c && is_lobby_shown)) {
        if (m_unk110 != -1 && m_view118 == nullptr) {
            m_cursor.Draw(context);
        }
        DrawMenu(m_menu168, context);
    } else if (m_step == 3) {
        if (m_menu168 != nullptr && m_unk170 != 0) {
            m_menu168->vf11(context);
        }
    }
    if (m_unk170 == 0) {
        if (CLobbyTextLogView::s_instance == nullptr) {
            sub_1403d2cd0();
        }
        CLobbyTextLogView::s_instance->Draw(context);
    }
    SetCullMode(device, 2);
    device->PopPriority();
    FinishJob(job);
}

void CControl::DrawMapJob(Job::HandlePrefix* job) {
    Eva::EmGeDeviceContext* device = GetContext(job)->GetGeDeviceContext();
    device->PushPriority();
    device->SetPrioritySubScene(0x1e);
    SetPriorityPass(device, 0);
    device->ApplyPriority();
    CMap::GetInstance()->PrepareDrawJob(job);
    device->PopPriority();
    FinishJob(job);
}

void CControl::DrawHudJob(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    SetPriorityScene(device, 3);
    device->SetPrioritySubScene(0x2b);
    SetPriorityPass(device, 0xd);
    device->SetPriorityUser(1);
    device->ApplyPriority();
    SetCullMode(device, 0);
    Sprite::System::DrawQueued(context);
    DrawMenu(m_menu180, context);
    DrawMenu(m_menu190, context);
    DrawMenu(m_menu198, context);
    DrawIfExists<CLobbySetupMatchingMenu>(context);
    if (CLobbyShopMenu::s_instance != nullptr && !CLobbyShopMenu::s_instance->IsInFront()) {
        CLobbyShopMenu::s_instance->Draw(context);
    }
    DrawIfExists<CLobbyPartyMenu>(context);
    DrawIfExists<CLobbyPartyMenuPrivate>(context);
    DrawIfExists<CLobbyPresentMenu>(context);
    DrawIfExists<CLobbyDuelSetting>(context);
    DrawIfExists<CLobbyLeaderBoardMenu>(context);
    DrawIfExists<CLobbyGenericMenu>(context);
    DrawIfExists<CLobbyMultipleChoiceMenu>(context);
    DrawIfExists<LobbyPhotoArt>(context);
    DrawIfExists<LobbyTVManager>(context);
    FesTVManager::GetInstancePtr()->Draw(context);
    DrawIfExists<CLobbySetupVoteMenu>(context);
    DrawIfExists<CLobbyFesFriendshipGaugeMenu>(context);
    DrawIfExists<CLobbyCheFriendshipGaugeMenu>(context);
    if (LobbyButtonGuide::s_instance != nullptr) {
        LobbyButtonGuide::s_instance->vf02(context);
    }
    device->PushPriority();
    device->SetPriorityUser(0x65);
    device->ApplyPriority();
    if (m_view118 != nullptr) {
        m_view118->vf02(context);
    }
    DrawMenu(m_menu158, context);
    DrawMenu(m_menu160, context);
    DrawMenu(m_menu640, context);
    DrawIfExists<CLobbyTutorial>(context);
    DrawMenu(m_menu1a0, context);
    DrawMenu(m_menu150, context);
    if (CLobbyShopMenu::s_instance != nullptr && CLobbyShopMenu::s_instance->IsInFront()) {
        CLobbyShopMenu::s_instance->Draw(context);
    }
    DrawIfExists<LobbyMenu8698>(context);
    device->PopPriority();
    SetCullMode(device, 2);
    device->PopPriority();
    FinishJob(job);
}

void CControl::DrawOtherCharaJob(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPrioritySubScene(0x1c);
    SetPriorityPass(device, 0);
    device->ApplyPriority();
    ILobbyChara* chara = static_cast<ILobbyChara*>(job->GetTarget());
    {
        const Eva::EmVector position = chara->m_position7f0;
        Common::LightingInterface::GetInstancePtr()->Apply(context, 0, position, 0, 0);
    }
    chara->vf37(context);
    device->PopPriority();
    FinishJob(job);
}

void CControl::FinishRenderMainJob(Job::HandlePrefix* job) {
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    if (scene != nullptr) {
        scene->PostRenderMain();
    }
    FinishJob(job);
}

// Not exact: one move is two instructions later in the game.
void CControl::RenderJob(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(0);
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
    device->PushPriority();
    device->SetPrioritySubScene(0x1c);
    SetPriorityPass(device, 0);
    device->ApplyPriority();
    scene->SetEnvMap(CMap::GetInstance()->GetEnvMap());

    device->PushPriority();
    device->SetPrioritySubScene(0x18);
    SetPriorityPass(device, 0);
    device->ApplyPriority();
    scene->PreRender();
    device->PopPriority();

    device->PushPriority();
    if (pass->NeedsRestart()) {
        pass->Restart();
    }
    pass->Execute();
    device->PopPriority();

    device->ApplyPriority();
    scene->PreRenderMain();
    device->PushPriority();
    device->SetPrioritySubScene(0x1a);
    SetPriorityPass(device, 2);
    device->ApplyPriority();
    scene->ClearMainScene();
    device->PopPriority();

    device->SetZBufferState(1, 1);
    device->PopPriority();
    Common::GameRenderPass::GetInstancePtr()->MirrorDrawContext();
    FinishJob(job);
}

void CControl::SubmitCharas(float) {
    CLobbyCharaManager* manager = CLobbyCharaManager::GetInstance();
    manager->sub_140497ee0();
    if (m_unk1a8 != 0) {
        return;
    }
    const unsigned int count = manager->sub_140498c30();
    for (unsigned int i = 0; i < count; ++i) {
        ILobbyChara* chara = manager->sub_140498c20(i);
        const float distance = *reinterpret_cast<float*>(reinterpret_cast<ILobbyObject*>(chara)->GetUnk2f8());
        if (chara->vf34(1)) {
            chara->sub_14048bf30(1);
            if (chara->m_unk5a8 != nullptr) {
                if (chara->m_unk9cc == 0) {
                    QueueJob(0x17, &CControl::DrawCharaJob, chara);
                } else {
                    QueueJob(0x17, &CControl::DrawOtherCharaJob, chara);
                }
            }
            CRenderPass::GetInstance()->SubmitDraw20(chara);
            if (distance <= 60.0f) {
                CRenderPass::GetInstance()->SubmitDraw7(chara);
                if (chara->sub_140489040()) {
                    CRenderPass::GetInstance()->SubmitDrawMain(chara);
                } else if (distance <= 30.0f) {
                    CRenderPass::GetInstance()->SubmitDrawMain(chara);
                }
            }
        }
    }
}

void CControl::DrawMapEffectsJob(Job::HandlePrefix* job) {
    CMap::GetInstance()->SortMaps();
    CMap::GetInstance()->DrawEffectJob(job);
    FinishJob(job);
}

void CControl::sub_1403e2ba0(const std::string& name) {
    CLobbyBgObjManager* manager = CLobbyBgObjManager::GetInstance();
    LobbyBGObjectEntry entry;
    entry.m_map_id = CMap::GetInstance()->GetMapId();
    entry.m_name30 = name;
    const int id = manager->Find(&entry);
    if (id != -1) {
        manager->Get(id)->sub_14017ab20(2);
    }
}

void CControl::SetArea(const std::string& name, const std::string& place, float radius, float arg) {
    if (m_area == nullptr) {
        m_area = new (nullptr, -1, nullptr) LobbyControlArea();
    }
    CMap* map = CMap::GetInstance();
    const int id = map->GetMapId();
    Eva::EmVector position;
    float angle;
    if (map->GetPlace(id, place.c_str(), &position, &angle, 1)) {
        m_area->m_position = position;
    }
    m_area->m_radius_squared = radius * radius;
    m_area->m_unk34 = arg;
    m_area->m_name = name;
    m_area->m_unk58 = 0;
    m_area->m_unk5c = 0;
    m_area->m_unk60 = -1;
}

void CControl::sub_1403e3990(int arg) {
    CMap* map = CMap::s_instance;
    if (map != nullptr && (map->GetUnk374() == 11 || map->GetUnk374() == 16)) {
        map->SetUnk1a0(arg);
    }
}

void CControl::SetPlayerSubBuffer(int enable) {
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    Common::CharaSubBufferDrawParam param;
    scene->GetCharaSubBufferDraw(0, param);
    param.unk10.Set(1.0f, 1.0f, 1.0f, 1.0f);
    scene->SetCharaSubBufferDraw(0, param);
    if (g_1415851d8 == nullptr) {
        sub_1402f9930();
    }
    Common::IChara* model = g_1415851d8->m_unk5a8;
    if (model != nullptr) {
        if (enable) {
            const int id = 0;
            model->vf133(4, &id);
        } else {
            model->vf134();
        }
    }
}

void CControl::FlushVfx(float) {
    const float elapsed = Common::GetFrameDelta();
    if (VfxManager::s_instance != nullptr) {
        VfxManager::s_instance->Flush(elapsed);
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
