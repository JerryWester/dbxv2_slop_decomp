#include "Game/MatchingLobby/CMain.h"
#include "Game/Common/Scene.h"
#include "XG/HeapManager.h"

#include <string>

// The local MlCharaEntry releases its name through the shared out-of-line
// std::string destructor (sub_140041a50), as in Lobby/CMain.cpp.
namespace std {
extern template basic_string<char>::~basic_string();
}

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

// g_ml_1415880a0 (0x478 bytes).
struct CMainMgr80A0 : public CMainPoly {
    CMainMgr80A0();        // 0x1404481f0 (CControl)
    static void Create();  // sub_1403b0cc0
    void Finalize();       // sub_140448c50
    void Func4487D0();     // sub_1404487d0
    unsigned char m_pad08[0x470];
};
extern CMainMgr80A0* g_ml_1415880a0;

// g_ml_14158b2e0 (0x328 bytes).
struct NetworkManager : public CMainPoly {
    NetworkManager();      // 0x14046ae80
    static void Create();  // sub_1404564b0 (deletes any old instance first)
    void Finalize();       // sub_14046b200
    void Func46B4B0(int arg);  // sub_14046b4b0
    unsigned char m_pad08[0x320];
};
extern NetworkManager* g_ml_14158b2e0;

// g_ml_14158b2e8 (0x70 bytes).
struct NetworkEventBuilder : public CMainPoly {
    NetworkEventBuilder();  // 0x140464180
    void Func4643E0();      // sub_1404643e0
    unsigned char m_pad08[0x68];
};
extern NetworkEventBuilder* g_ml_14158b2e8;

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
    static void Create();  // sub_1404563c0
    void Load();           // sub_14045f430
    void Release();        // sub_140413490
    int IsLoaded();        // sub_1404134a0
    void Finalize();       // sub_140413680
};
extern CMainMgrB2D8* g_ml_14158b2d8;

struct CMainMgr8108 : public CMainPoly {
    static void Create();  // sub_1403b3f20
    int IsLoaded();        // sub_14045fdd0
    void Load();           // sub_14045fe20
};
extern CMainMgr8108* g_ml_141588108;

struct CMainMgr8228 : public CMainPoly {
    static void Create();  // sub_1403beb20
    void Release();        // sub_1404bd280
    int IsLoaded();        // sub_1404bd290
    void Load(int flags);  // sub_1404bd2d0
};
extern CMainMgr8228* g_ml_141588228;

struct CMainMgr8268 : public CMainPoly {
    static void Create();  // sub_1403bea20
    int IsLoaded();        // sub_140442d80
    void Load(int arg);    // sub_140442ff0
};
extern CMainMgr8268* g_ml_141588268;

struct CMainMgr86D0 : public CMainPoly {
    static void Create();  // sub_1403d2810
    void Load();           // sub_1403eb4a0
};
extern CMainMgr86D0* g_ml_1415886d0;

// 0xe0-byte entry of the dat_141568240 table; the same type as Lobby/CMain.cpp's
// LobbyCharaEntry (that TU keeps its own local declaration).
struct MlCharaEntry {
    MlCharaEntry() : m_unk7c(0), m_unk80(0), m_unk84(0) { Clear(); }

    void Clear();  // sub_1402040f0

    unsigned char m_pad00[0x7c];   // +0x00
    int m_unk7c;                   // +0x7c
    int m_unk80;                   // +0x80
    int m_unk84;                   // +0x84
    unsigned char m_pad88[0x8];    // +0x88
    int m_id;                      // +0x90
    unsigned char m_pad94[0x1c];   // +0x94
    std::string m_name;            // +0xb0
    unsigned char m_padd0[0x10];   // +0xd0
};

struct MlCharaTable {
    MlCharaEntry* AddEntry();                       // sub_140279e60
    void Register(int id);                          // sub_140279f00
    MlCharaEntry* Find(int id);                     // sub_14027a330
    void Set(const MlCharaEntry* entry, int arg);   // sub_14027a660
};
extern MlCharaTable* g_ml_141568240;

struct MlAccessory {
    MlAccessory* Get();                                  // ret_this_140020B50
    void Apply(MlCharaEntry* entry, int index);          // nt_ki_blast_type_140653830
};

struct MlSaveSystem {
    MlAccessory* GetAccessory(int index);  // nt_multi_accessory_phase0_140828B40
};
extern MlSaveSystem* g_ml_141568310;

void MlCleanup3C73C0();  // sub_1403c73c0

extern CMainPoly* g_ml_1415886c0;
extern CMainPoly* g_ml_1415886b0;
extern CMainPoly* g_ml_1415886a8;
extern CMainPoly* g_ml_141588578;
extern CMainPoly* g_ml_141588260;
extern CMainPoly* g_ml_1415881f8;
extern CMainPoly* g_ml_1415886a0;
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
extern CMainPoly* g_ml_1415880d0;
extern CMainPoly* g_ml_141585210;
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

inline void CMain::Finalize() {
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
            NetworkManager::Create();
        }
        g_ml_14158b2e0->Finalize();

        DeleteTypedSingleton(g_ml_141588228);

        g_ml_14157f5b8->Finalize();
        Common::Scene::GetInstancePtr()->Finalize();

        if (g_ml_141588258 == nullptr) {
            CMainMgr8258::Create();
        }
        g_ml_141588258->Finalize();

        m_initialized = 0;
    }
}

inline void CMain::Unload() {
    if (g_ml_14158b2d8 != nullptr) {
        g_ml_14158b2d8->Finalize();
    }

    m_grass.Finalize();
}

CMain::~CMain() {
    Finalize();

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
    DeleteTypedSingleton(g_ml_14158b2e8);
    DeleteTypedSingleton(g_ml_14158b2d8);
    DeleteSingleton(g_ml_1415880d0);
    DeleteSingleton(g_ml_141585210);
    DeleteTypedSingleton(g_ml_141588268);
    DeleteTypedSingleton(g_ml_1415886d0);
    DeleteTypedSingleton(g_ml_141588108);
    DeleteSingleton(g_ml_141582a40);
    DeleteSingleton(g_ml_141588110);
    DeleteSingleton(g_ml_1415885f0);
    DeleteSingleton(g_ml_1415885f8);

    MlCleanup3C73C0();

    DeleteSingleton(g_ml_141588570);

    Unload();

    if (m_obj50 != nullptr) {
        delete m_obj50;
        m_obj50 = nullptr;
    }
}


int CMain::IsLoaded() {
    if (g_ml_141588108 == nullptr) {
        CMainMgr8108::Create();
    }
    if (g_ml_141588108->IsLoaded() == 0) {
        return 0;
    }
    if (g_ml_141588228 == nullptr) {
        CMainMgr8228::Create();
    }
    if (g_ml_141588228->IsLoaded() == 0) {
        return 0;
    }
    if (g_ml_141588268 == nullptr) {
        CMainMgr8268::Create();
    }
    if (g_ml_141588268->IsLoaded() == 0) {
        return 0;
    }
    if (g_ml_14158b2d8 == nullptr) {
        CMainMgrB2D8::Create();
    }
    if (g_ml_14158b2d8->IsLoaded() == 0) {
        return 0;
    }
    if (m_grass.IsLoaded() == 0) {
        return 0;
    }
    return 1;
}

void CMain::Load() {
    if (g_ml_141588108 == nullptr) {
        CMainMgr8108::Create();
    }
    g_ml_141588108->Load();

    if (g_ml_141588228 == nullptr) {
        CMainMgr8228::Create();
    }
    g_ml_141588228->Load(0x2f);

    if (g_ml_141588268 == nullptr) {
        CMainMgr8268::Create();
    }
    g_ml_141588268->Load(1);

    if (g_ml_1415886d0 == nullptr) {
        CMainMgr86D0::Create();
    }
    g_ml_1415886d0->Load();

    if (g_ml_14158b2d8 == nullptr) {
        CMainMgrB2D8::Create();
    }
    g_ml_14158b2d8->Load();

    m_grass.Load();
}

void CMain::Release() {
    if (g_ml_141588228 == nullptr) {
        CMainMgr8228::Create();
    }
    g_ml_141588228->Release();

    if (g_ml_14158b2d8 == nullptr) {
        CMainMgrB2D8::Create();
    }
    g_ml_14158b2d8->Release();
}

void CMain::Initialize() {
    m_initialized = 1;
    for (int i = 1; i < 14; ++i) {
        g_ml_141568240->Register(i);
    }
    for (unsigned int i = 50; i < 57; ++i) {
        g_ml_141568240->Register(i);
    }
    g_ml_141568240->Register(120);
    if (g_ml_141568240->Find(0) == nullptr) {
        g_ml_141568240->AddEntry()->m_id = 0;
    }

    {
        MlCharaEntry entry;
        g_ml_141568310->GetAccessory(-1)->Get()->Apply(&entry, -1);
        entry.m_id = 0;
        g_ml_141568240->Set(&entry, 0);
    }

    if (g_ml_14158b2e0 == nullptr) {
        g_ml_14158b2e0 = XG_NEW NetworkManager();
    }
    g_ml_14158b2e0->Finalize();
    if (g_ml_14158b2e8 == nullptr) {
        g_ml_14158b2e8 = XG_NEW NetworkEventBuilder();
    }
    g_ml_14158b2e8->Func4643E0();
    if (g_ml_14158b2e0 == nullptr) {
        g_ml_14158b2e0 = XG_NEW NetworkManager();
    }
    g_ml_14158b2e0->Func46B4B0(0);
    if (g_ml_1415880a0 == nullptr) {
        g_ml_1415880a0 = XG_NEW CMainMgr80A0();
    }
    g_ml_1415880a0->Func4487D0();

    SetProc(&CMain::Proc456AB0);
}

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
