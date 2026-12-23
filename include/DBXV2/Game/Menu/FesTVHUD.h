#pragma once

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Game { namespace Menu {
class ButtonGuide;

// Button guide in front of the festival screen of the lobby. Vtable
// 0x1410b4f80, without a base class; Lobby::FesTVManager makes the object
// (0x1403eea40). GUESS: method names.
class FesTVHUD {
public:
    FesTVHUD();           // 0x14052b9a0
    virtual ~FesTVHUD();  // ??_G 0x14052ba20
    virtual void Update(float elapsed);               // 0x14052bc40
    virtual void Draw(Eva::EmDrawContext* context);   // 0x1404102c0

    // Whether the player stands at the screen and may zoom in on it.
    int CanZoom();  // 0x14052ba80

private:
    ButtonGuide* m_guide8;
};
static_assert(sizeof(FesTVHUD) == 0x10, "end of the guide");
} }
}
