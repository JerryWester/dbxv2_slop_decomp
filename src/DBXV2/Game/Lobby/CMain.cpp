#include "Game/Lobby/CMain.h"
#include "Game/Common/Scene.h"
#include "Game/Common/System/CFontManager.h"

#include <string>

// The local LobbyCharaEntry releases its name through the shared out-of-line
// std::string destructor (sub_140041a50).
namespace std {
extern template basic_string<char>::~basic_string();
}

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
    static void Create();  // sub_1403f3280
    void Load();           // sub_1404134b0
    void Release();        // sub_140413490
    int IsLoaded();        // sub_1404134a0
    void Finalize();       // sub_140413680
};
extern LobbyMgr8778* g_lb_141588778;

struct LobbyMgr80D8 : public CMainPoly {
    static void Create();  // sub_1403b3ea0
    int IsLoaded();        // sub_140414390
    void Load();           // sub_140414490
};
extern LobbyMgr80D8* g_lb_1415880d8;

struct LobbyMgr8228 : public CMainPoly {
    static void Create();  // sub_1403beb20
    void Release();        // sub_1404bd280
    int IsLoaded();        // sub_1404bd290
    void Load(int flags);  // sub_1404bd2d0
};
extern LobbyMgr8228* g_lb_141588228;

struct LobbyMgr8268 : public CMainPoly {
    static void Create();  // sub_1403bea20
    int IsLoaded();        // sub_140442d80
    void Load(int arg);    // sub_140442ff0
};
extern LobbyMgr8268* g_lb_141588268;

struct LobbyMgr86D0 : public CMainPoly {
    static void Create();  // sub_1403d2810
    void Load();           // sub_1403eb4a0
};
extern LobbyMgr86D0* g_lb_1415886d0;

extern int g_lb_1414b83f0;

// 0xe0-byte entry of the dat_141568240 table (stride 0xe0 in sub_14027a330).
struct LobbyCharaEntry {
    LobbyCharaEntry() : m_unk7c(0), m_unk80(0), m_unk84(0) { Clear(); }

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

struct LobbyCharaTable {
    LobbyCharaEntry* AddEntry();                       // sub_140279e60
    void Register(int id);                             // sub_140279f00
    LobbyCharaEntry* Find(int id);                     // sub_14027a330
    void Set(const LobbyCharaEntry* entry, int arg);   // sub_14027a660
};
extern LobbyCharaTable* g_lb_141568240;

struct LobbyAccessory {
    LobbyAccessory* Get();                                  // ret_this_140020B50
    void Apply(LobbyCharaEntry* entry, int index);          // nt_ki_blast_type_140653830
};

struct LobbySaveSystem {
    LobbyAccessory* GetAccessory(int index);  // nt_multi_accessory_phase0_140828B40
};
extern LobbySaveSystem* g_lb_141568310;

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
extern CMainPoly* g_lb_141582a40;
extern CMainPoly* g_lb_141588110;
extern CMainPoly* g_lb_1415885f0;
extern CMainPoly* g_lb_1415885f8;
extern CMainPoly* g_lb_141588570;

inline void CMain::Finalize() {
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
        DeleteTypedSingleton(g_lb_141588228);

        g_lb_14157f5b8->Finalize();
        Common::Scene::GetInstancePtr()->Finalize();

        if (g_lb_141588258 == nullptr) {
            LobbyMgr8258::Create();
        }
        g_lb_141588258->Finalize();

        m_initialized = 0;
    }
}

inline void CMain::Unload() {
    if (g_lb_141588778 != nullptr) {
        g_lb_141588778->Finalize();
    }

    m_grass.Finalize();
    Common::System::CFontManager::GetInstance()->IsLoaded(m_font_index);
}

CMain::~CMain() {
    Finalize();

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
    DeleteTypedSingleton(g_lb_141588268);
    DeleteTypedSingleton(g_lb_1415886d0);
    DeleteTypedSingleton(g_lb_1415880d8);
    DeleteSingleton(g_lb_141582a40);
    DeleteSingleton(g_lb_141588110);
    DeleteSingleton(g_lb_1415885f0);
    DeleteSingleton(g_lb_1415885f8);

    LobbyCleanup3C73C0();

    DeleteSingleton(g_lb_141588570);

    Unload();

    if (m_obj58 != nullptr) {
        delete m_obj58;
        m_obj58 = nullptr;
    }
}


int CMain::IsLoaded() {
    if (g_lb_1415880d8 == nullptr) {
        LobbyMgr80D8::Create();
    }
    if (g_lb_1415880d8->IsLoaded() == 0) {
        return 0;
    }
    if (g_lb_141588228 == nullptr) {
        LobbyMgr8228::Create();
    }
    if (g_lb_141588228->IsLoaded() == 0) {
        return 0;
    }
    if (g_lb_141588268 == nullptr) {
        LobbyMgr8268::Create();
    }
    if (g_lb_141588268->IsLoaded() == 0) {
        return 0;
    }
    if (Common::System::CFontManager::GetInstance()->IsLoaded(m_font_index) == 0) {
        return 0;
    }
    if (g_lb_141588778 == nullptr) {
        LobbyMgr8778::Create();
    }
    if (g_lb_141588778->IsLoaded() == 0) {
        return 0;
    }
    if (m_grass.IsLoaded() == 0) {
        return 0;
    }
    return 1;
}

void CMain::Load() {
    if (g_lb_1415880d8 == nullptr) {
        LobbyMgr80D8::Create();
    }
    g_lb_1415880d8->Load();

    if (g_lb_1414b83f0 == 16) {
        if (g_lb_141588228 == nullptr) {
            LobbyMgr8228::Create();
        }
        g_lb_141588228->Load(0x11f);
    } else {
        if (g_lb_141588228 == nullptr) {
            LobbyMgr8228::Create();
        }
        g_lb_141588228->Load(0x1f);
    }

    if (g_lb_141588268 == nullptr) {
        LobbyMgr8268::Create();
    }
    g_lb_141588268->Load(0);

    if (g_lb_1415886d0 == nullptr) {
        LobbyMgr86D0::Create();
    }
    g_lb_1415886d0->Load();

    if (g_lb_141588778 == nullptr) {
        LobbyMgr8778::Create();
    }
    g_lb_141588778->Load();

    m_grass.Load();
}

void CMain::Release() {
    if (g_lb_141588228 == nullptr) {
        LobbyMgr8228::Create();
    }
    g_lb_141588228->Release();

    if (g_lb_141588778 == nullptr) {
        LobbyMgr8778::Create();
    }
    g_lb_141588778->Release();
}

void CMain::Initialize() {
    m_initialized = 1;
    for (int i = 1; i < 14; ++i) {
        g_lb_141568240->Register(i);
    }
    for (unsigned int i = 50; i < 57; ++i) {
        g_lb_141568240->Register(i);
    }
    g_lb_141568240->Register(120);
    if (g_lb_141568240->Find(0) == nullptr) {
        g_lb_141568240->AddEntry()->m_id = 0;
    }

    {
        LobbyCharaEntry entry;
        g_lb_141568310->GetAccessory(-1)->Get()->Apply(&entry, -1);
        entry.m_id = 0;
        g_lb_141568240->Set(&entry, 0);
    }

    SetProc(&CMain::Proc3F3930);
}

int CMain::IsFinalized() {
    return m_initialized == 0;
}

void CMain::Update() {
    if (m_initialized != 0) {
        sub_1404115d0();
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
