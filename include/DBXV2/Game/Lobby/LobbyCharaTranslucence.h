#pragma once
#include <vector>

namespace XG {
namespace Game {
namespace Common {
class IChara;
}

namespace Lobby {

// Fades up to 32 characters together through the sub buffers of the scene.
// The class name is from RTTI (vtable 0x14109fe10); member and method names
// are guesses.
class LobbyCharaTranslucence {
public:
    LobbyCharaTranslucence();              // 0x1404a4520
    virtual ~LobbyCharaTranslucence();     // 0x1404a46d0, deleting 0x1404a4780
    int SetChara(Common::IChara* chara, int index);  // 0x1404a4850, 0 if the place is taken
    void Reset();                          // 0x1404a4870
    // With keep set, a fade that still runs goes on from its present value.
    void Start(float from, float to, unsigned short frames, int keep);  // 0x1404a4900
    void Update(float elapsed);            // 0x1404a4ab0

private:
    enum { CHARA_MAX = 32 };

    std::vector<Common::IChara*> m_charas; // +0x08, not owned
    float m_from;                          // +0x20
    float m_to;                            // +0x24
    float m_blend;                         // +0x28
    float m_unk2c;                         // +0x2c, only cleared
    unsigned short m_frames;               // +0x30
    int m_active;                          // +0x34
    int m_changing;                        // +0x38
};
static_assert(sizeof(LobbyCharaTranslucence) == 0x40, "LobbyCharaTranslucence size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
