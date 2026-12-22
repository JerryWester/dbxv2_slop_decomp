#pragma once
#include "Game/Lobby/CProc.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {

namespace Common {

struct GrassActionResourceLoader {
    int IsLoaded();   // sub_1402c6a00
    void Load();      // sub_1402c6a50
    void Finalize();  // sub_1402c6b00
    ~GrassActionResourceLoader();  // 0x1402c6910
    unsigned char m_data[0x18];
};

}  // namespace Common

// RTTI: XG::Game::IMatchingLobby (vtable 0x141097a48: nine _purecall slots,
// then the virtual destructor in slot 9). The same shape as ILobby.
class IMatchingLobby {
public:
    // GUESS: names. The one lobby object, owned by Event::MatchingLobbyPhase.
    static void Create();                  // 0x140447fe0
    static void Destroy();                 // 0x140448060
    static IMatchingLobby* GetInstance();  // 0x140448090

    virtual void Load() = 0;            // [0]
    virtual void Release() = 0;         // [1]
    virtual int IsLoaded() = 0;         // [2]
    virtual void Unload() = 0;          // [3]
    virtual void Initialize() = 0;      // [4]
    virtual void Update() = 0;          // [5]
    virtual void vf06() = 0;            // [6]
    virtual int IsFinalized() = 0;      // [7]
    virtual int vf08() = 0;             // [8]
    virtual ~IMatchingLobby();          // [9] 0x140447f90 (non-deleting body)

private:
    static IMatchingLobby* s_instance;  // dat_14158b248
};

namespace MatchingLobby {

class CMainPoly {
public:
    virtual ~CMainPoly() {}
};

// Matching-lobby counterpart of Lobby::CMain (same bases and interface).
class CMain : public Lobby::CProc<CMain>, public IMatchingLobby {
public:
    CMain();  // 0x140455530
    virtual ~CMain();
    virtual void Finalize();  // primary slot 2 (0x1404572d0)

    // IMatchingLobby (adjusted this = CMain + 0x40)
    virtual void Load();          // 0x1404565e0
    virtual void Release();       // 0x1404566a0
    virtual int IsLoaded();       // 0x140456530
    virtual void Unload();        // 0x1404566f0
    virtual void Initialize();    // 0x140457030
    virtual void Update();        // ICF-shared with Lobby::CMain::Update (0x1403f41c0)
    virtual void vf06();          // ICF-folded shared_vfunc_1403F3570
    virtual int IsFinalized();    // ICF-shared with Lobby::CMain::IsFinalized (0x1403f3560)
    virtual int vf08();           // ICF-folded shared_vfunc_1403F3530

private:
    void Proc456AB0();  // sub_140456ab0: state function installed by Initialize

    int m_initialized;                             // +0x48
    int m_pad4c;                                   // +0x4c
    CMainPoly* m_obj50;                            // +0x50
    Common::GrassActionResourceLoader m_grass;     // +0x58
};

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
