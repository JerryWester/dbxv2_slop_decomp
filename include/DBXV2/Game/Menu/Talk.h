#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG {
namespace Eva {
class EmDrawContext;
class EmTextureContainer;
class IEmSpriteContainer;
}
namespace Game { namespace Menu {
// Talk window with the face and the name of a character. RTTI names
// Menu::OggyBaseSe as the only parent; vtable 0x1410cf220, functions
// 0x1405f3ff0..0x1405f6db0. Only the interface that AutoTalk uses; the members
// are open. GUESS: method names and argument meanings.
class Talk : public OggyBaseSe {
public:
    Talk();                            // 0x1405f3ff0
    ~Talk() override;                  // ??_G 0x1405f43a0
    void vf03() override;              // 0x1405f4e60
    void vf04() override;              // 0x1405f4d80
    void vf09(float elapsed) override;  // 0x1405f57c0
    void vf17(const OggyEventPrefix* event) override {}

    void BindSprite(int index, Eva::IEmSpriteContainer* sprites, Eva::EmTextureContainer* textures);  // 0x1405f51a0
    void SetText(const wchar_t* text);                                                               // 0x1405f5120
    void Start(int unknown1, int unknown2, int chara, int unknown4, int unknown5, int unknown6, const void* unknown7,
               Eva::EmTextureContainer* face, int unknown9, int unknown10, int unknown11, int unknown12);  // 0x1405f5420
    void DrawMessage(Eva::EmDrawContext* context);     // 0x1405f4a80
    void DrawSprites(Eva::EmDrawContext* context);  // 0x1405f4b20
    void SetState(int mask, int enabled) { SetStateMask(mask, enabled); }

private:
    unsigned char m_unknown1f0[0x5b0];
};
static_assert(sizeof(Talk) == 0x7a0, "allocation in AutoTalk::StateSetup");
}}}  // namespace XG::Game::Menu
