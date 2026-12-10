#include "Game/Lobby/CMain.h"
#include "Game/Common/Scene.h"

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;
}

namespace XG {
namespace Game {
namespace Lobby {

using MatchingLobby::CMainPoly;

namespace {

inline void DeleteSingleton(CMainPoly*& ptr) {
    if (ptr != nullptr) {
        delete ptr;
        ptr = nullptr;
    }
}

template <class T>
inline void DeleteTypedSingleton(T*& ptr) {
    if (ptr != nullptr) {
        delete ptr;
        ptr = nullptr;
    }
}

}  // namespace

struct LobbyMgr8098 : public CMainPoly {
    static void Create();  // sub_1403b0c40
    void Finalize();       // sub_1403d3e90
};
extern LobbyMgr8098* g_lb_141588098;

struct LobbyMgr7F5B8 {
    void Finalize();       // sub_1402d09b0
};
extern LobbyMgr7F5B8* g_lb_14157f5b8;

struct LobbyMgr8258 : public CMainPoly {
    static void Create();  // sub_1403beaa0
    void Finalize();       // sub_140412900
};
extern LobbyMgr8258* g_lb_141588258;

struct LobbyMgr8778 : public CMainPoly {
    void Finalize();       // sub_140413680
};
extern LobbyMgr8778* g_lb_141588778;

class LobbyService {
public:
    virtual ~LobbyService() {}
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03(int id) = 0;  // [3] +0x18
};

LobbyService* GetLobbyService();  // sub_1402e3550
void LobbyCleanup3C73C0();        // sub_1403c73c0

extern CMainPoly* g_lb_1415886c0;
extern CMainPoly* g_lb_1415886b0;
extern CMainPoly* g_lb_1415886a8;
extern CMainPoly* g_lb_141588578;
extern CMainPoly* g_lb_1415886b8;
extern CMainPoly* g_lb_141588260;
extern CMainPoly* g_lb_1415881f8;
extern CMainPoly* g_lb_1415886a0;
extern CMainPoly* g_lb_141588588;
extern CMainPoly* g_lb_141588228;
extern CMainPoly* g_lb_141588580;
extern CMainPoly* g_lb_141588680;
extern CMainPoly* g_lb_1415886c8;
extern CMainPoly* g_lb_141588690;
extern CMainPoly* g_lb_141588590;
extern CMainPoly* g_lb_141588650;
extern CMainPoly* g_lb_141588698;
extern CMainPoly* g_lb_141588610;
extern CMainPoly* g_lb_141588640;
extern CMainPoly* g_lb_141588630;
extern CMainPoly* g_lb_141588628;
extern CMainPoly* g_lb_141588620;
extern CMainPoly* g_lb_141588618;
extern CMainPoly* g_lb_141588600;
extern CMainPoly* g_lb_1415881c8;
extern CMainPoly* g_lb_141588608;
extern CMainPoly* g_lb_141585208;
extern CMainPoly* g_lb_1415885e8;
extern CMainPoly* g_lb_1415851c8;
extern CMainPoly* g_lb_141588780;
extern CMainPoly* g_lb_141588770;
extern CMainPoly* g_lb_141588670;
extern CMainPoly* g_lb_141588668;
extern CMainPoly* g_lb_1415885e0;
extern CMainPoly* g_lb_141585268;
extern CMainPoly* g_lb_141585210;
extern CMainPoly* g_lb_141588268;
extern CMainPoly* g_lb_1415886d0;
extern CMainPoly* g_lb_1415880d8;
extern CMainPoly* g_lb_141582a40;
extern CMainPoly* g_lb_141588110;
extern CMainPoly* g_lb_1415885f0;
extern CMainPoly* g_lb_1415885f8;
extern CMainPoly* g_lb_141588570;

CMain::~CMain() {
    if (m_initialized != 0) {
        if (g_lb_141588098 == nullptr) {
            LobbyMgr8098::Create();
        }
        g_lb_141588098->Finalize();

        DeleteSingleton(g_lb_1415886c0);
        DeleteSingleton(g_lb_1415886b0);
        DeleteSingleton(g_lb_1415886a8);
        DeleteSingleton(g_lb_141588578);
        DeleteSingleton(g_lb_1415886b8);
        DeleteSingleton(g_lb_141588260);
        DeleteSingleton(g_lb_1415881f8);
        DeleteSingleton(g_lb_1415886a0);
        DeleteSingleton(g_lb_141588588);
        DeleteSingleton(g_lb_141588228);

        g_lb_14157f5b8->Finalize();
        Common::Scene::GetInstancePtr()->Finalize();

        if (g_lb_141588258 == nullptr) {
            LobbyMgr8258::Create();
        }
        g_lb_141588258->Finalize();

        m_initialized = 0;
    }

    DeleteSingleton(g_lb_141588580);
    DeleteSingleton(g_lb_141588680);
    DeleteSingleton(g_lb_1415886c8);
    DeleteSingleton(g_lb_141588690);
    DeleteSingleton(g_lb_141588590);
    DeleteSingleton(g_lb_141588650);
    DeleteSingleton(g_lb_141588698);
    DeleteSingleton(g_lb_141588610);
    DeleteSingleton(g_lb_141588640);
    DeleteSingleton(g_lb_141588630);
    DeleteSingleton(g_lb_141588628);
    DeleteSingleton(g_lb_141588620);
    DeleteSingleton(g_lb_141588618);
    DeleteSingleton(g_lb_141588600);
    DeleteSingleton(g_lb_1415881c8);
    DeleteSingleton(g_lb_141588608);
    DeleteTypedSingleton(g_lb_141588258);
    DeleteTypedSingleton(g_lb_141588098);
    DeleteSingleton(g_lb_141585208);
    DeleteSingleton(g_lb_1415885e8);
    DeleteSingleton(g_lb_1415851c8);
    DeleteSingleton(g_lb_1415886c0);
    DeleteSingleton(g_lb_1415886b0);
    DeleteSingleton(g_lb_1415886a8);
    DeleteSingleton(g_lb_141588578);
    DeleteSingleton(g_lb_1415886b8);
    DeleteSingleton(g_lb_141588260);
    DeleteSingleton(g_lb_1415881f8);
    DeleteSingleton(g_lb_1415886a0);
    DeleteSingleton(g_lb_141588588);
    DeleteSingleton(g_lb_141588780);
    DeleteSingleton(g_lb_141588770);
    DeleteSingleton(g_lb_141588670);
    DeleteSingleton(g_lb_141588668);
    DeleteSingleton(g_lb_1415885e0);
    DeleteTypedSingleton(g_lb_141588778);
    DeleteSingleton(g_lb_141585268);
    DeleteSingleton(g_lb_141585210);
    DeleteSingleton(g_lb_141588268);
    DeleteSingleton(g_lb_1415886d0);
    DeleteSingleton(g_lb_1415880d8);
    DeleteSingleton(g_lb_141582a40);
    DeleteSingleton(g_lb_141588110);
    DeleteSingleton(g_lb_1415885f0);
    DeleteSingleton(g_lb_1415885f8);

    LobbyCleanup3C73C0();

    DeleteSingleton(g_lb_141588570);

    if (g_lb_141588778 != nullptr) {
        g_lb_141588778->Finalize();
    }

    m_grass.Finalize();
    GetLobbyService()->vf03(m_unk50);

    if (m_obj58 != nullptr) {
        delete m_obj58;
        m_obj58 = nullptr;
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
