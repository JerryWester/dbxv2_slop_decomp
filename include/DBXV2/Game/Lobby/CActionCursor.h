#pragma once
#include <string>

#include "Game/Common/Message/TextDraw.h"
#include "XG/Heap.h"

namespace XG {
namespace Eva {
class EmDrawContext;
class IEmSpriteContainer;
class IEmSpriteNode;
}

namespace Game {
namespace Lobby {

// RTTI: XG::Game::Lobby::CActionCursorLayoutFixer, vtable 0x1410844e8.
class CActionCursorLayoutFixer {
public:
    virtual ~CActionCursorLayoutFixer() {}  // deleting 0x1403c2e90
};

// The cursor that shows an action the player can start in the lobby: a sprite
// with a text. The class name is from RTTI (vtable 0x1410844f8); member and
// method names are guesses.
class CActionCursor : public CActionCursorLayoutFixer {
public:
    CActionCursor();                       // 0x1403c2c70
    virtual ~CActionCursor();              // 0x1403c2ce0, deleting 0x1403c2db0
    void Draw(Eva::EmDrawContext* context);  // 0x1403c2ed0
    void Release();                        // 0x1403c3040
    void Hide();                           // 0x1403c32c0

private:
    Eva::IEmSpriteContainer* m_container;  // +0x08
    Eva::IEmSpriteNode* m_node;            // +0x10
    Common::Message::TextDraw m_textDraw;  // +0x18
    const void* m_unk70;                   // +0x70, the text is drawn when it is set
    std::wstring m_text;                   // +0x78
    bool m_ready;                          // +0x98
    int m_visible;                         // +0x9c
};
static_assert(sizeof(CActionCursor) == 0xa0, "CActionCursor size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
