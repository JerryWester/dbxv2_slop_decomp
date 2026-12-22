#pragma once

namespace XG {
namespace Eva {
class EmDrawContext;
class EmTextureContainer;
class IEmSpriteBatch;
class IEmSpriteNode;
}
namespace Game {
namespace Battle { class CharacterFileHandle; }
namespace Menu {
// The moving background picture of the archive (OSQ_BG). RTTI gives the class
// without a parent; vtable 0x1410da4f8. GUESS: method and member names.
class OsqArchiveBack {
public:
    OsqArchiveBack();                        // 0x140633320
    virtual ~OsqArchiveBack();               // 0x140633350, ??_G 0x140633380

    void Create();                           // 0x140633570
    int IsCreated();                         // 0x140633680
    void Release();                          // 0x140633690
    void Draw(Eva::EmDrawContext* context);  // 0x1406336f0
    void Request();                          // 0x140633720
    void ReleaseAll();                       // 0x140633770, also the files
    void Update(float delta);                // 0x1406337f0
    int IsLoaded();                          // folded: 0x14050eee0

private:
    void Animate(Eva::IEmSpriteNode* node);  // 0x1406333d0

    Battle::CharacterFileHandle* m_sprite_file08;
    Battle::CharacterFileHandle* m_texture_file10;
    Eva::EmTextureContainer* m_textures18;
    Eva::IEmSpriteNode* m_node20;
    Eva::IEmSpriteBatch* m_batch28;
};
static_assert(sizeof(OsqArchiveBack) == 0x30, "end of the members");
}}}  // namespace XG::Game::Menu
