#pragma once
#include "Game/Lobby/ILobbyChara.h"
#include "XG/Heap.h"

namespace XG {
namespace Job {
struct HandlePrefix;
}

namespace Game {
namespace Lobby {

// GUESS: name. What the constructor clears as one block; its use is not known.
struct LobbyHologramUnkbec {
    int m_unk00[10];
};

// A character shown as a hologram in the lobby.
// Its vtable is 0x1410a0b58. Slots 10, 34, 35 and 52 share their bodies with
// CLobbyStatueChara; slots 36 and 38 are empty.
class CLobbyHologramChara : public ILobbyChara {
public:
    CLobbyHologramChara();                                // 0x1404a71f0
    virtual ~CLobbyHologramChara() { CLobbyHologramChara::vf19(); }  // deleting 0x1404a7260
    virtual void vf20() override;                         // 0x1404a77c0 called when the model is there
    virtual void vf35(Eva::EmDrawContext* context) override;  // 0x1404a72b0 draws the model

    virtual void vf36(Eva::EmDrawContext*) override {}
    virtual void vf38(Eva::EmDrawContext*) override {}
    virtual const Eva::EmVector* vf52() override;         // 0x1404a7300

    static void operator delete(void* p) { XG::HeapFree(p); }

    void UpdateJob(Job::HandlePrefix* job);               // 0x1404a79c0 GUESS: name, the job of the update
    void Update();                                        // 0x1404a7a50 GUESS: name
    int sub_14001f590();                                  // 0x14001f590 (folded: 0)
    float sub_14004b940();                                // 0x14004b940 (folded) the seconds since the last frame
    void sub_1404908b0();                                 // 0x1404908b0 GUESS: of ILobbyChara
    void sub_1404a79a0();                                 // 0x1404a79a0 lets the model take over a changed scale

    unsigned int m_flagsbe0;        // +0xbe0 1: set up, 4: scale taken over, 8: always motion 500, 0x10: updated once, 0x20: group shown
    float m_scalebe4;               // +0xbe4
    float m_unkbe8;                 // +0xbe8 the scale the model has
    LobbyHologramUnkbec m_unkbec;   // +0xbec
    unsigned char m_padc14[0xc];    // +0xc14
};
static_assert(sizeof(CLobbyHologramChara) == 0xc20, "CLobbyHologramChara size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
