#pragma once
#include "Game/Common/Chara.h"
#include "Game/Lobby/ILobbyChara.h"
#include "XG/Heap.h"

namespace XG {
namespace Job {
struct HandlePrefix;
}

namespace Game {
namespace Lobby {

// GUESS: name. What the constructor clears as one block; its use is not known.
struct LobbyStatueUnkbec {
    int m_unk00[10];
};

// A character shown as a statue in the lobby.
// Its vtable is 0x1410a2440. Slots 10, 34, 35 and 52 share their bodies with
// CLobbyHologramChara; slots 36 and 38 are empty.
class CLobbyStatueChara : public ILobbyChara {
public:
    CLobbyStatueChara();                                // 0x1404b0ef0
    virtual ~CLobbyStatueChara() { CLobbyStatueChara::vf19(); }  // deleting 0x1404b0f60
    virtual void vf20() override;                         // 0x1404b1250 called when the model is there

    virtual void vf35(Eva::EmDrawContext* context) override {
        Common::IChara* model = m_unk5a8;
        if (model != nullptr && vf34(1) != 0) {
            model->vf09(context);
        }
    }
    virtual void vf36(Eva::EmDrawContext*) override {}
    virtual void vf38(Eva::EmDrawContext*) override {}
    virtual const Eva::EmVector* vf52() override { return reinterpret_cast<const Eva::EmVector*>(&m_unkbec); }

    static void operator delete(void* p) { XG::HeapFree(p); }

    void UpdateJob(Job::HandlePrefix* job);               // 0x1404b1460 GUESS: name, the job of the update
    void Update();                                        // 0x1404b14f0 GUESS: name
    int sub_14001f590();                                  // 0x14001f590 (folded: 0)
    float sub_14004b940();                                // 0x14004b940 (folded) the seconds since the last frame
    void sub_1404908b0();                                 // 0x1404908b0 GUESS: of ILobbyChara
    void sub_1404b1440(void* value);                      // 0x1404b1440 sets +0xc18
    void SetScale(float scale);                           // 0x1404b1450

    unsigned int m_flagsbe0;        // +0xbe0 1: set up, 4: scale taken over, 0x10: updated once, 0x20: group shown, 0x40: +0xc18 given to the model
    float m_scalebe4;               // +0xbe4
    float m_unkbe8;                 // +0xbe8 the scale the model has
    LobbyStatueUnkbec m_unkbec;   // +0xbec
    unsigned char m_padc14[0x4];    // +0xc14
    void* m_unkc18;                 // +0xc18 goes to the model once
};
static_assert(sizeof(CLobbyStatueChara) == 0xc20, "CLobbyStatueChara size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
