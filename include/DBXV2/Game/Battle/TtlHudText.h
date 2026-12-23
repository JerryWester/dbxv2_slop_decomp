#pragma once
#include "Eva/EmMath.h"

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Game {
namespace Sprite {
class Sprite;
}
namespace Battle {

// A text that is drawn at the place of a sprite node. Caller view only: the
// bodies are not written, all names are guesses.
class TtlHudText {
public:
    TtlHudText();   // 0x1406630e0
    ~TtlHudText();  // 0x140663110

    void Init(const wchar_t* text, int unk1, int unk2, int unk3, float width, float height, int unk6, int unk7,
              int unk8);                      // 0x1406632c0
    void Release();                           // 0x140663420
    void Draw(Eva::EmDrawContext* context);   // 0x140663450
    int IsReady();                            // 0x1406634e0
    void SetText(const wchar_t* text, int unk1);  // 0x140663770
    void Place(Sprite::Sprite* sprite, unsigned int index, Eva::EmVector position, float alpha,
               const Eva::EmVector& scale, int unk5);  // 0x140663cc0
    void Func37D9D0(int unk0);                // 0x14037d9d0

private:
    void* m_unk00[14];
};
static_assert(sizeof(TtlHudText) == 0x70, "element size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
