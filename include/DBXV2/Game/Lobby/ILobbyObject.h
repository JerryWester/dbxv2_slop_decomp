#pragma once
#include "XG/Heap.h"
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Lobby {

// RTTI: XG::Game::Lobby::ILobbyObjectLayoutFixer, vtable 0x1410a17b0.
class ILobbyObjectLayoutFixer {
public:
    virtual ~ILobbyObjectLayoutFixer() {}  // deleting 0x1404aa510
};

// RTTI: XG::Game::Lobby::ILobbyObject, vtable 0x1410a17c0 (18 slots). An object of the lobby map: statues, holograms,
// background objects. Only the interface that CLobbyBGObject needs; the layout is open.
// Method names are GUESSES.
class ILobbyObject : public ILobbyObjectLayoutFixer {
public:
    ILobbyObject();                          // 0x1404aa380
    virtual ~ILobbyObject();                 // 0x1404aa440, deleting 0x1404aa4a0
    virtual int vf01();                      // 0x1404aabe0
    virtual void Release();                  // 0x1404aa5d0
    virtual void vf03();                     // 0x14001f580 (folded, empty)
    virtual void Update();                   // 0x1404ab6b0
    virtual void vf05();                     // 0x1404aad60
    virtual void* vf06();                    // 0x14007d760 (folded)
    virtual int vf07();                      // 0x140043140 (folded)
    virtual int vf08();                      // 0x14001fa10 (folded, 1)
    virtual void SetMuted(int muted);        // 0x14001f580 (folded, empty)
    virtual void vf10();                     // 0x14001f580 (folded, empty)
    virtual void vf11();                     // 0x1404aab10
    virtual int IsLoaded();                  // 0x14001fa10 (folded, 1)
    virtual void vf13();                     // 0x1404abd70
    virtual void vf14();                     // 0x14001f580 (folded, empty)
    virtual void vf15();                     // 0x14001f580 (folded, empty)
    virtual void vf16();                     // 0x14001f580 (folded, empty)
    virtual void vf17();                     // 0x1404abce0

    void sub_14001f580();                    // 0x14001f580 (folded, empty)
    void SetState(int state);                // 0x140043410 (folded)
    int sub_1400431a0();                     // 0x1400431a0 (folded)
    void sub_14004b940();                    // 0x14004b940 (folded)
    void sub_14017ab80(int value);           // 0x14017ab80 (folded)
    void sub_140385160(int id);              // 0x140385160 (folded)
    int* GetMapId();                         // 0x1404aaa60 (folded)
    void* GetModel();                        // 0x1404aaae0
    int Create(const void* param);           // 0x1404aab50
    void ReleaseModel();                     // 0x1404aae00

private:
    unsigned char m_pad008[0x8];
    Eva::EmVector m_pad010[0x35];  // GUESS: only the alignment
};

static_assert(sizeof(ILobbyObject) == 0x360, "ILobbyObject size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
