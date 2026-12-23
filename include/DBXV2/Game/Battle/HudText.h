#pragma once
#include "Eva/EmMath.h"
#include "Game/Common/Message/TextDraw.h"
#undef interface  // from windows.h; a member name in Job/Helper.h and the menu headers

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Game {
namespace Sprite {
class Sprite;
}
namespace Battle {

// A text of the HUD that is drawn at the place of a sprite node. It has a
// TextDraw as its first member. No RTTI. GUESS: class, method and member names.
class HudText {
public:
    HudText();   // 0x1406630e0
    ~HudText();  // 0x140663110

    // Both do nothing if the text is ready. is_padded puts a space before and
    // after the text. The last two arguments go to TextDraw.
    void InitHtml(const wchar_t* text, unsigned int kind, unsigned int align_x, unsigned int align_y, float width,
                  float height, int is_padded, unsigned int requested, unsigned int fallback);  // 0x140663150
    void Init(const wchar_t* text, unsigned int kind, unsigned int align_x, unsigned int align_y, float width,
              float height, int is_padded, unsigned int requested, unsigned int fallback);  // 0x1406632c0
    void Release();                          // 0x140663420
    void Draw(Eva::EmDrawContext* context);  // 0x140663450
    int IsReady();                           // 0x1406634e0
    void SetAlign(unsigned int align_x, unsigned int align_y);  // 0x1406634f0
    void SetHtmlText(const wchar_t* text, int is_padded);       // 0x140663540
    void SetText(const wchar_t* text, int is_padded);           // 0x140663770
    // Move the text to a node of the sprite and make it no wider than the
    // polygon of the node. Place also takes in the scale of the entry.
    void PlaceHtml(const Sprite::Sprite* sprite, int index, const Eva::EmVector& position, float alpha,
                   const Eva::EmVector& scale, int is_animated);  // 0x1406639a0
    void Place(const Sprite::Sprite* sprite, int index, const Eva::EmVector& position, float alpha,
               const Eva::EmVector& scale, int is_animated);  // 0x140663cc0
    void SetVisible(int is_visible);  // 0x14037d9d0, folded

private:
    enum { kLastKind = 5 };

    Common::Message::TextDraw m_draw00;
    int m_kind58;
    int m_is_visible5c;
    int m_is_ready60;
    int m_has_text64;
    int m_is_placed68;
};
static_assert(sizeof(HudText) == 0x70, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
