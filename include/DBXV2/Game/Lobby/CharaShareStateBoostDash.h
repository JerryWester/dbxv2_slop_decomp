#pragma once
#include "Game/Lobby/ICharaState.h"
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Lobby {

class CharaStateShareBase : public ICharaState {
public:
    virtual ~CharaStateShareBase() {}
    virtual void vf01() override;

protected:
    // GUESS: name and owner. Returns 0; identical-code folding merged its
    // body with CharaStateNull::vf03, which is where BoostDash's call lands.
    // The call passes no float, so it takes only `this`.
    int checkInterrupt();

    unsigned char m_share_pad[0x28];  // 0x18..0x3f
};

class CharaShareStateBoostDash : public CharaStateShareBase {
public:
    virtual ~CharaShareStateBoostDash();
    virtual void vf01() override;
    virtual void vf02() override;
    virtual int vf03(float elapsed) override;

private:
    Eva::EmVector m_vec40;   // 0x40..0x4f
    unsigned int m_unk50;    // 0x50
    unsigned int m_unk54;    // 0x54
    int m_unk58;             // 0x58 dash time left, in 1/0x3c0000 s
    unsigned int m_unk5c;    // 0x5c
    int m_unk60;             // 0x60
    int m_unk64;             // 0x64
    void* m_effects[36];     // 0x68..0x187 (0x120 bytes)
    unsigned int m_unk188;   // 0x188
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
