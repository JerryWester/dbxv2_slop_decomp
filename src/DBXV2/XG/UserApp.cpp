#include "XG/UserApp.h"
#include <shellapi.h>
#undef interface  // a member name in the menu headers
#include "Game/Common/CSoundPlay.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/Message/TextDrawManager.h"
#include "Game/Common/Pad/CVibration.h"
#include "Game/Common/ScrFade.h"
#include "Game/Common/TtlCommonTimer.h"
#include "Game/Demo/MainSystem.h"
#include "Game/Sound/System.h"
#include "Game/Sprite/System.h"
#include "Game/Vfx/Object.h"
#include "XG/Heap.h"
#include "XG/OggyManager.h"
#include "XG/Thread.h"
#include "render_pass_x64/Game/Common/GameRenderPass.h"
#include "render_pass_x64/Game/Common/Scene.h"
#include "render_pass_x64/XG/SingletonObj.h"

namespace XG {

XGCORE_API void LoadEvaCoreModule();
XGCORE_API void LoadEvaSpriteModule();
XGCORE_API void LoadEvaVfxModule();

// Singletons created at start-up whose own headers are not recovered. Only the
// Singleton base and, where a creator is listed here, the size are known.
namespace Game {
class SystemResourceManager : public Singleton<SystemResourceManager> {
public:
    SystemResourceManager();
    virtual ~SystemResourceManager();

private:
    void* m_unknown08[3];
};
static_assert(sizeof(SystemResourceManager) == 0x20, "allocation size");
}

namespace Game { namespace Battle {
class BattleInterface : public Singleton<BattleInterface> {
public:
    virtual ~BattleInterface();
};
class TraningManager : public Singleton<TraningManager> {
public:
    TraningManager();
    virtual ~TraningManager();

private:
    void* m_unknown08[11];
};
static_assert(sizeof(TraningManager) == 0x60, "allocation size");
}}

namespace Game { namespace Common {
class AvatarDataManager : public Singleton<AvatarDataManager> {
public:
    virtual ~AvatarDataManager();
};
class CharaTechniqueTable : public Singleton<CharaTechniqueTable> {
public:
    virtual ~CharaTechniqueTable();
};
class CmnCharaResource : public Singleton<CmnCharaResource> {
public:
    virtual ~CmnCharaResource();
};
class DailyMissionManager : public Singleton<DailyMissionManager> {
public:
    DailyMissionManager();
    virtual ~DailyMissionManager();
};
static_assert(sizeof(DailyMissionManager) == 0x8, "allocation size");
class InputMgr : public Singleton<InputMgr> {
public:
    virtual ~InputMgr();
};
class LoadIllustManager : public Singleton<LoadIllustManager> {
public:
    LoadIllustManager();
    virtual ~LoadIllustManager();

private:
    void* m_unknown08[3];
};
static_assert(sizeof(LoadIllustManager) == 0x20, "allocation size");
class MapShadowManager : public Singleton<MapShadowManager> {
public:
    virtual ~MapShadowManager();
};
class SceneShaderParam : public Singleton<SceneShaderParam> {
public:
    virtual ~SceneShaderParam();
};
class SpecParamSystem : public Singleton<SpecParamSystem> {
public:
    virtual ~SpecParamSystem();
};
class SubSceneProcedureManager : public Singleton<SubSceneProcedureManager> {
public:
    virtual ~SubSceneProcedureManager();
};
}}

namespace Game { namespace Common { namespace Keyboard {
class CSystem : public Singleton<CSystem> {
public:
    virtual ~CSystem();
};
}}}

namespace Game { namespace Common { namespace Pad {
class CSystem : public Singleton<CSystem> {
public:
    virtual ~CSystem();
};
}}}

namespace Game { namespace Common { namespace System {
class CClipCapture : public Singleton<CClipCapture> {
public:
    virtual ~CClipCapture();
};
class CPlayGo : public Singleton<CPlayGo> {
public:
    virtual ~CPlayGo();
};
class CSetting : public Singleton<CSetting> {
public:
    virtual ~CSetting();
};
class CShare : public Singleton<CShare> {
public:
    virtual ~CShare();
};
class CSocailFeedback : public Singleton<CSocailFeedback> {
public:
    virtual ~CSocailFeedback();
};
class RemotePlay : public Singleton<RemotePlay> {
public:
    virtual ~RemotePlay();
};
}}}

namespace Game { namespace ContontoTV {
class MainSystem : public Singleton<MainSystem> {
public:
    virtual ~MainSystem();
};
}}

namespace Game { namespace Event {
class System : public Singleton<System> {
public:
    virtual ~System();
};
class TtlSubSystem : public Singleton<TtlSubSystem> {
public:
    TtlSubSystem();
    virtual ~TtlSubSystem();

private:
    void* m_unknown08[6];
};
static_assert(sizeof(TtlSubSystem) == 0x38, "allocation size");
}}

namespace Game { namespace Lobby {
class CHelperAvatarManager : public Singleton<CHelperAvatarManager> {
public:
    virtual ~CHelperAvatarManager();
};
class CLobbyCache : public Singleton<CLobbyCache> {
public:
    virtual ~CLobbyCache();
};
class FesTVManager : public Singleton<FesTVManager> {
public:
    FesTVManager();
    virtual ~FesTVManager();

private:
    void* m_unknown08[23];
};
static_assert(sizeof(FesTVManager) == 0xc0, "allocation size");
}}

namespace Game { namespace Menu {
class BattleSpecManager : public Singleton<BattleSpecManager> {
public:
    virtual ~BattleSpecManager();
};
class Main : public Singleton<Main> {
public:
    virtual ~Main();
};
}}

namespace Game { namespace Movie {
class MainSystem : public Singleton<MainSystem> {
public:
    virtual ~MainSystem();
};
}}

namespace Game { namespace Quest {
class QuestManager : public Singleton<QuestManager> {
public:
    virtual ~QuestManager();
};
}}

namespace Game {
namespace Common {
// GUESS: names. The slots the application calls.
class IFileSystem {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void AttachThread(unsigned int thread_id) = 0;
    virtual void DetachThread(unsigned int thread_id) = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void vf20() = 0;
    virtual void vf21() = 0;
    virtual void Update() = 0;
};
namespace Message { int HasSharedTextDrawManager(); }
}

// Reached by address only; the names say nothing about their use.
extern void* g_141568158;
extern void* g_1415681c0;
extern void* g_1415681c8;
extern void* g_1415681d0;
extern void* g_1415681e0;
extern void* g_1415681e8;
extern void* g_1415681f8;
extern int g_141580ca4;
extern bool g_141568118;  // the last input device was a pad

void sub_140049570();
void sub_1400494e0();
void sub_14015ae50(void* self, bool pad);
void sub_1402a8b00();
void sub_1402a8bc0(const char* name);
void sub_1402f1810(void* self, bool pad);
void sub_1402f9af0(void* self, const char* reason);
void sub_1402ffc50(void* self);
void sub_140309db0();
void sub_140309e80();
void sub_14030a2b0();
void sub_140379440(void* self);
void sub_1403afa30(void* self, int value);
void sub_1403afa70(void* self);
void sub_140669500(void* self);
void sub_140670f50();

}  // namespace Game

extern SingletonObjList* g_singleton_objects;  // 0x141568148

template <class T>
void RegisterSingleton() {
    SingletonObjList* singletons = g_singleton_objects;
    singletons->push_back(XG_NEW SingletonObj<T>(XG_NEW T));
}

template void RegisterSingleton<Game::Common::DailyMissionManager>();
template void RegisterSingleton<Game::Lobby::FesTVManager>();
template void RegisterSingleton<Game::Common::LoadIllustManager>();
template void RegisterSingleton<Game::Vfx::ObjectCompiledManager>();
template void RegisterSingleton<Game::SystemResourceManager>();
template void RegisterSingleton<Game::Battle::TraningManager>();
template void RegisterSingleton<Game::Common::TtlCommonTimer>();
template void RegisterSingleton<Game::Event::TtlSubSystem>();

template class SingletonObj<Game::Common::AvatarDataManager>;
template class SingletonObj<Game::Battle::BattleInterface>;
template class SingletonObj<Game::Menu::BattleSpecManager>;
template class SingletonObj<Game::Common::System::CClipCapture>;
template class SingletonObj<Game::Lobby::CHelperAvatarManager>;
template class SingletonObj<Game::Lobby::CLobbyCache>;
template class SingletonObj<Game::Common::System::CPlayGo>;
template class SingletonObj<Game::Common::System::CSetting>;
template class SingletonObj<Game::Common::System::CShare>;
template class SingletonObj<Game::Common::System::CSocailFeedback>;
template class SingletonObj<Game::Common::CSoundPlay>;
template class SingletonObj<Game::Common::Keyboard::CSystem>;
template class SingletonObj<Game::Common::Pad::CSystem>;
template class SingletonObj<Game::Common::Pad::CVibration>;
template class SingletonObj<Game::Common::CharaTechniqueTable>;
template class SingletonObj<Game::Common::CmnCharaResource>;
template class SingletonObj<Game::Common::DailyMissionManager>;
template class SingletonObj<Game::Lobby::FesTVManager>;
template class SingletonObj<Game::Common::GameRenderPass>;
template class SingletonObj<Game::Common::InputMgr>;
template class SingletonObj<Game::Common::JobManager>;
template class SingletonObj<Game::Common::LoadIllustManager>;
template class SingletonObj<Game::Menu::Main>;
template class SingletonObj<Game::ContontoTV::MainSystem>;
template class SingletonObj<Game::Demo::MainSystem>;
template class SingletonObj<Game::Movie::MainSystem>;
template class SingletonObj<Game::Common::MapShadowManager>;
template class SingletonObj<Game::Vfx::ObjectCompiledManager>;
template class SingletonObj<Game::Quest::QuestManager>;
template class SingletonObj<Game::Common::System::RemotePlay>;
template class SingletonObj<Game::Common::Scene>;
template class SingletonObj<Game::Common::SceneShaderParam>;
template class SingletonObj<Game::Common::ScrFade>;
template class SingletonObj<Game::Common::SpecParamSystem>;
template class SingletonObj<Game::Common::SubSceneProcedureManager>;
template class SingletonObj<Game::Event::System>;
template class SingletonObj<Game::Sound::System>;
template class SingletonObj<Game::Sprite::System>;
template class SingletonObj<Game::SystemResourceManager>;
template class SingletonObj<Game::Battle::TraningManager>;
template class SingletonObj<Game::Common::TtlCommonTimer>;
template class SingletonObj<Game::Event::TtlSubSystem>;

UserApp::UserApp() : m_unknown0c(0) {
    LoadEvaCoreModule();
    LoadEvaSpriteModule();
    LoadEvaVfxModule();
    Game::sub_1402a8bc0("BIRD");
    Game::sub_1400494e0();
    m_unknown08 = false;
}

inline UserApp::~UserApp() {
    Game::sub_140309db0();
    Game::sub_140049570();
    Game::sub_1402a8b00();
}

// Called by every worker thread when it starts (0) and ends (1).
void UserApp::OnWorkerThread(int event) {
    switch (event) {
    case 0:
        Game::sub_14030a2b0();
        if (Game::Common::HasFileSystem()) Game::Common::GetFileSystem()->AttachThread(ThreadGetID());
        break;
    case 1:
        Game::sub_140309e80();
        if (Game::Common::HasFileSystem()) Game::Common::GetFileSystem()->DetachThread(ThreadGetID());
        break;
    }
}

void UserApp::OnBoot(Afx::Mode mode, int arg) {
    Game::sub_1403afa30(Game::g_1415681f8, 0);
}

void UserApp::OnPostUpdate() {
    if (m_unknown0c && Game::Common::IsLastFrameworkFrame() && sub_140790760()) sub_140790710()->Update();
}

void UserApp::OnPostRender() {
    if (Game::Common::GameRenderPass* render_pass = Game::Common::GameRenderPass::GetInstancePtr()) {
        render_pass->OnSyncRender();
    }
    if (sub_140790760()) sub_140790710()->SetOwnerThread(ThreadGetID());
    if (!m_unknown0c && Game::Common::IsLastFrameworkFrame() && sub_140790760()) sub_140790710()->Update();
}

void UserApp::OnSync() {
    if (Game::Common::IsLastFrameworkFrame()) {
        Game::Common::GetFileSystem()->Update();
        if (Game::Common::GameRenderPass* render_pass = Game::Common::GameRenderPass::GetInstancePtr()) {
            render_pass->OnSync();
        }
        if (Game::g_1415681d0) Game::sub_140669500(Game::g_1415681d0);
        Game::sub_1402ffc50(Game::g_1415681c8);
        if (Game::Vfx::ObjectCompiledManager* objects = Game::Vfx::ObjectCompiledManager::GetInstancePtr()) {
            objects->Flush();
        }
    }
}

void UserApp::OnReset(Afx::Mode mode) {
    Game::Common::ResetFrameDelta();
    if (Game::g_1415681e8) Game::sub_1402f9af0(Game::g_1415681e8, "on exitGame");
    if (Game::g_1415681e0) Game::sub_140379440(Game::g_1415681e0);
    Game::sub_1403afa30(Game::g_1415681f8, -1);
    Game::sub_1403afa70(Game::g_1415681f8);
    if (sub_140790760()) {
        sub_140790710()->ResetTextTranslates();
        sub_140790710()->ResetTextureSets();
    }
    if (Game::Common::Message::HasSharedTextDrawManager()) {
        Game::Common::Message::GetSharedTextDrawManager()->InvalidateEntries();
    }
}

void UserApp::OnLostDevice() {
    if (Game::Common::GameRenderPass* render_pass = Game::Common::GameRenderPass::GetInstancePtr()) {
        render_pass->OnLostDevice();
    }
    if (sub_140790760()) sub_140790710()->OnLostDevice();
}

ErrorCode UserApp::OnResetDevice() {
    if (Game::Common::GameRenderPass* render_pass = Game::Common::GameRenderPass::GetInstancePtr()) {
        render_pass->OnResetDevice();
    }
    if (sub_140790760()) sub_140790710()->OnResetDevice();
    if (Game::Common::Message::HasSharedTextDrawManager()) {
        Game::Common::Message::GetSharedTextDrawManager()->InvalidateEntries();
    }
    return kErrorCode_Success;
}

void UserApp::OnChangeInputDevice(bool pad) {
    Game::g_141568118 = pad;
    Game::sub_1402f1810(Game::g_141568158, pad);
    Game::sub_140670f50();
    if (Game::g_141580ca4) Game::sub_14015ae50(Game::g_1415681c0, pad);
}

int UserApp::OnWindowMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_DROPFILES) {
        char path[MAX_PATH];
        DragQueryFileA(reinterpret_cast<HDROP>(wp), 0, path, sizeof(path));
    }
    return 0;
}

}  // namespace XG
