#pragma once
#include "Game/MatchingLobby/CMain.h"
#include "Game/Lobby/CProc.h"

namespace XG {
namespace Game {

// RTTI: XG::Game::ILobby (vtable 0x141084370: nine _purecall slots, then the
// virtual destructor in slot 9).
class ILobby {
public:
    // GUESS: names. The one lobby object.
    static void Create();          // 0x1403c2a70
    static void Destroy();         // 0x1403c2af0
    static ILobby* GetInstance();  // 0x1403c2b20

    virtual void Load() = 0;            // [0]
    virtual void Release() = 0;         // [1]
    virtual int IsLoaded() = 0;         // [2]
    virtual void Unload() = 0;          // [3]
    virtual void Initialize() = 0;      // [4]
    virtual void Update() = 0;          // [5]
    virtual void vf06() = 0;            // [6]
    virtual int IsFinalized() = 0;      // [7]
    virtual int vf08() = 0;             // [8]
    virtual ~ILobby();                  // [9] 0x1403c2a20

private:
    static ILobby* s_instance;  // dat_141588288
};

namespace Lobby {

class CMain : public CProc<CMain>, public ILobby {
public:
    CMain();  // 0x1403f2110
    virtual ~CMain();
    virtual void Finalize();  // primary slot 2 (0x1403f4020)

    // ILobby (adjusted this = CMain + 0x40)
    virtual void Load();          // 0x1403f33d0
    virtual void Release();       // 0x1403f34a0
    virtual int IsLoaded();       // 0x1403f3300
    virtual void Unload();        // 0x1403f34f0
    virtual void Initialize();    // 0x1403f3e90
    virtual void Update();        // 0x1403f41c0
    virtual void vf06();          // ICF-folded shared_vfunc_1403F3570
    virtual int IsFinalized();    // 0x1403f3560
    virtual int vf08();           // ICF-folded shared_vfunc_1403F3530

private:
    void Proc3F3930();  // sub_1403f3930: state function installed by Initialize

    int m_initialized;                             // +0x48
    int m_pad4c;                                   // +0x4c
    unsigned int m_font_index;                     // +0x50 (CFontManager slot)
    int m_pad54;                                   // +0x54
    MatchingLobby::CMainPoly* m_obj58;             // +0x58
    Common::GrassActionResourceLoader m_grass;     // +0x60
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
