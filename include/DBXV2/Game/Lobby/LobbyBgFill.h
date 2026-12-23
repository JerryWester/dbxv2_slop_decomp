#pragma once
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Lobby {

// Fills the background behind a lobby scene with a colour that changes over
// a number of frames. The class name is from RTTI (vtable 0x14109ce50);
// member and method names are guesses.
class LobbyBgFill {
public:
    LobbyBgFill();                 // 0x1404831c0
    virtual ~LobbyBgFill();        // 0x140483200, deleting 0x1404832d0
    // With keep set, a fill that still changes goes on from its present colour.
    void Start(const Eva::EmColor& from, const Eva::EmColor& to, unsigned short frames, int blendMode, int keep);  // 0x1404833c0
    void Update(float dt);         // 0x140483570

private:
    Eva::EmColor m_from;           // +0x10
    Eva::EmColor m_to;             // +0x20
    Eva::EmColor m_color;          // +0x30
    Eva::EmColor m_step;           // +0x40, change per frame
    unsigned short m_frames;       // +0x50
    int m_blendMode;               // +0x54, blend mode of the scene fill
    int m_active;                  // +0x58
    int m_changing;                // +0x5c
};
static_assert(sizeof(LobbyBgFill) == 0x60, "LobbyBgFill size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
