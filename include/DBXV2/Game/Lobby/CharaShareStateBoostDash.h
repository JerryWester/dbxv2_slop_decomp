#pragma once
#include <string.h>
#include "Game/Lobby/CharaStateShareBase.h"
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Lobby {

// GUESS: names. 16.16 fixed-point frame countdown (0x3c0000 = 60 << 16 per
// second). Accessing it through its own inline members keeps retail's
// in-memory compare and subtract (claim 650).
struct LobbyFrameTimer {
    LobbyFrameTimer() : m_value(0) {}
    bool Expired() const { return m_value <= 0; }
    void Advance(float elapsed) { m_value -= static_cast<__int64>(elapsed * 3932160.0f); }
    int m_value;
};

class CharaShareStateBoostDash : public CharaStateShareBase {
public:
    explicit CharaShareStateBoostDash(ILobbyChara* chara) : CharaStateShareBase(chara, LOBBY_STATE_BOOST_DASH, -1) {
        memset(m_effects, 0, sizeof(m_effects));
        m_vec40 = Eva::EmMathConst::vW;
        m_unk50 = 0;
        m_unk54 = 0;
        m_unk58.m_value = 0;
        m_unk5c = 0;
        m_unk60 = -1;
        m_unk64 = 0.0f;
        m_unk188.m_value = 0;
    }
    virtual ~CharaShareStateBoostDash();
    virtual void vf01() override;
    virtual void vf02() override;
    virtual int vf03(float elapsed) override;
    virtual float vf05() override { return 0.125f; }
    virtual float vf06() override { return 0.785398185f; }  // 45 degrees

private:
    Eva::EmVector m_vec40;   // 0x40..0x4f
    unsigned int m_unk50;    // 0x50
    unsigned int m_unk54;    // 0x54
    LobbyFrameTimer m_unk58; // 0x58 dash time left, in 1/0x3c0000 s
    unsigned int m_unk5c;    // 0x5c
    int m_unk60;             // 0x60
    float m_unk64;           // 0x64
    void* m_effects[36];     // 0x68..0x187 (0x120 bytes)
    LobbyFrameTimer m_unk188;  // 0x188
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
