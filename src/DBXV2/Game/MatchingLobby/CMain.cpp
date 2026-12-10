#include "Game/MatchingLobby/CMain.h"
#include "Game/Common/Scene.h"

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;
}

namespace XG {
namespace Game {
namespace MatchingLobby {

namespace {

inline void DeleteSingleton(CMainPoly*& ptr) {
    if (ptr != nullptr) {
        delete ptr;
        ptr = nullptr;
    }
}

}  // namespace

struct CMainMgr80A0 : public CMainPoly {
    static void Create();  // sub_1403b0cc0
    void Finalize();       // sub_140448c50
};
extern CMainMgr80A0* g_ml_1415880a0;

struct CMainMgrB2E0 : public CMainPoly {
    static void Create();  // sub_1404564b0
    void Finalize();       // sub_14046b200
};
extern CMainMgrB2E0* g_ml_14158b2e0;

struct CMainMgr7F5B8 {
    void Finalize();       // sub_1402d09b0
};
extern CMainMgr7F5B8* g_ml_14157f5b8;

struct CMainMgr8258 : public CMainPoly {
    static void Create();  // sub_1403beaa0
    void Finalize();       // sub_140412900
};
extern CMainMgr8258* g_ml_141588258;

struct CMainMgrB2D8 : public CMainPoly {
    void Finalize();       // sub_140413680
};
extern CMainMgrB2D8* g_ml_14158b2d8;

void MlCleanup3C73C0();  // sub_1403c73c0

extern CMainPoly* g_ml_1415886c0;
extern CMainPoly* g_ml_1415886b0;
extern CMainPoly* g_ml_1415886a8;
extern CMainPoly* g_ml_141588578;
extern CMainPoly* g_ml_141588260;
extern CMainPoly* g_ml_1415881f8;
extern CMainPoly* g_ml_1415886a0;
extern CMainPoly* g_ml_141588228;
extern CMainPoly* g_ml_141588650;
extern CMainPoly* g_ml_141588640;
extern CMainPoly* g_ml_141588628;
extern CMainPoly* g_ml_141588620;
extern CMainPoly* g_ml_141588618;
extern CMainPoly* g_ml_141588600;
extern CMainPoly* g_ml_1415881c8;
extern CMainPoly* g_ml_141588608;
extern CMainPoly* g_ml_141585208;
extern CMainPoly* g_ml_1415885e8;
extern CMainPoly* g_ml_1415851c8;
extern CMainPoly* g_ml_141588780;
extern CMainPoly* g_ml_141588770;
extern CMainPoly* g_ml_141588670;
extern CMainPoly* g_ml_141588668;
extern CMainPoly* g_ml_1415885e0;
extern CMainPoly* g_ml_14158b2e8;
extern CMainPoly* g_ml_1415880d0;
extern CMainPoly* g_ml_141585210;
extern CMainPoly* g_ml_141588268;
extern CMainPoly* g_ml_1415886d0;
extern CMainPoly* g_ml_141588108;
extern CMainPoly* g_ml_141582a40;
extern CMainPoly* g_ml_141588110;
extern CMainPoly* g_ml_1415885f0;
extern CMainPoly* g_ml_1415885f8;
extern CMainPoly* g_ml_141588570;

template <class T>
inline void DeleteTypedSingleton(T*& ptr) {
    if (ptr != nullptr) {
        delete ptr;
        ptr = nullptr;
    }
}

CMain::~CMain() {
    if (m_initialized != 0) {
        if (g_ml_1415880a0 == nullptr) {
            CMainMgr80A0::Create();
        }
        g_ml_1415880a0->Finalize();

        DeleteSingleton(g_ml_1415886c0);
        DeleteSingleton(g_ml_1415886b0);
        DeleteSingleton(g_ml_1415886a8);
        DeleteSingleton(g_ml_141588578);
        DeleteSingleton(g_ml_141588260);
        DeleteSingleton(g_ml_1415881f8);
        DeleteSingleton(g_ml_1415886a0);

        if (g_ml_14158b2e0 == nullptr) {
            CMainMgrB2E0::Create();
        }
        g_ml_14158b2e0->Finalize();

        DeleteSingleton(g_ml_141588228);

        g_ml_14157f5b8->Finalize();
        Common::Scene::GetInstancePtr()->Finalize();

        if (g_ml_141588258 == nullptr) {
            CMainMgr8258::Create();
        }
        g_ml_141588258->Finalize();

        m_initialized = 0;
    }

    DeleteSingleton(g_ml_141588650);
    DeleteSingleton(g_ml_141588640);
    DeleteSingleton(g_ml_141588628);
    DeleteSingleton(g_ml_141588620);
    DeleteSingleton(g_ml_141588618);
    DeleteSingleton(g_ml_141588600);
    DeleteSingleton(g_ml_1415881c8);
    DeleteSingleton(g_ml_141588608);
    DeleteTypedSingleton(g_ml_141588258);
    DeleteTypedSingleton(g_ml_1415880a0);
    DeleteSingleton(g_ml_141585208);
    DeleteSingleton(g_ml_1415885e8);
    DeleteSingleton(g_ml_1415851c8);
    DeleteSingleton(g_ml_1415886c0);
    DeleteSingleton(g_ml_1415886b0);
    DeleteSingleton(g_ml_1415886a8);
    DeleteSingleton(g_ml_141588578);
    DeleteSingleton(g_ml_141588260);
    DeleteSingleton(g_ml_1415881f8);
    DeleteSingleton(g_ml_1415886a0);
    DeleteSingleton(g_ml_141588780);
    DeleteSingleton(g_ml_141588770);
    DeleteSingleton(g_ml_141588670);
    DeleteSingleton(g_ml_141588668);
    DeleteSingleton(g_ml_1415885e0);
    DeleteTypedSingleton(g_ml_14158b2e0);
    DeleteSingleton(g_ml_14158b2e8);
    DeleteTypedSingleton(g_ml_14158b2d8);
    DeleteSingleton(g_ml_1415880d0);
    DeleteSingleton(g_ml_141585210);
    DeleteSingleton(g_ml_141588268);
    DeleteSingleton(g_ml_1415886d0);
    DeleteSingleton(g_ml_141588108);
    DeleteSingleton(g_ml_141582a40);
    DeleteSingleton(g_ml_141588110);
    DeleteSingleton(g_ml_1415885f0);
    DeleteSingleton(g_ml_1415885f8);

    MlCleanup3C73C0();

    DeleteSingleton(g_ml_141588570);

    if (g_ml_14158b2d8 != nullptr) {
        g_ml_14158b2d8->Finalize();
    }

    m_grass.Finalize();

    if (m_obj50 != nullptr) {
        delete m_obj50;
        m_obj50 = nullptr;
    }
}

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
