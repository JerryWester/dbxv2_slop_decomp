#pragma once
#include <vector>

namespace XG {
namespace Eva {
class EmDrawContext;
class EmTextureContainer;
class IEmSpriteBatch;
class IEmSpriteNode;
}  // namespace Eva
namespace Game {
namespace Battle { class CharacterFileHandle; }
namespace Menu { class HudDemo; }
namespace Demo {

struct FileHeader;

// The texts of a cutscene at the bottom of the screen and a sprite that is
// drawn over it, a member of its player.
// GUESS: all names; there is no RTTI.
class Caption {
public:
    Caption();                                                         // 0x1403780c0
    ~Caption();                                                        // 0x1403780f0

    void Draw(Eva::EmDrawContext* context);                            // 0x140378210
    int IsLoaded();                                                    // 0x140378310 also creates the sprites
    void Load(const FileHeader* file);                                 // 0x1403784e0
    void StartSprites();                                               // 0x140378510
    void Release();                                                    // 0x140378540
    void ShowText(const char* name, int value1, int value2, int frames);  // 0x140378670
    void ShowPicture(int value1, int value2);                          // 0x1403786e0
    void sub_140378730();
    void HideText();                                                   // 0x140378750
    void Update(float seconds);                                        // 0x140378780

private:
    enum {
        FILE_SPRITE = 0,
        FILE_TEXTURE = 1,
        FILE_COUNT = 2
    };

    void LoadHud(const FileHeader* file);                              // 0x1403787f0
    void sub_140378d20(const FileHeader* file);                        // not read; presumably requests m_files

    // GUESS: a part of its own; the game clears the pointer first.
    struct Text {
        Text() : m_hud(nullptr) { m_restFrames = 0.0f; }

        float m_restFrames;    // +0x00
        Menu::HudDemo* m_hud;  // +0x08
    };

    Text m_text;                                     // +0x00
    Battle::CharacterFileHandle* m_files[FILE_COUNT];  // +0x10
    Eva::EmTextureContainer* m_textures;             // +0x20
    Eva::IEmSpriteBatch* m_batch;                    // +0x28
    std::vector<Eva::IEmSpriteNode*> m_nodes;        // +0x30
    int m_isStarted;                                 // +0x48
};
static_assert(sizeof(Caption) == 0x50, "Caption size");

}  // namespace Demo
}  // namespace Game
}  // namespace XG
