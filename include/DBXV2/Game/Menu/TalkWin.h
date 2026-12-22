#pragma once
#include "ao/CProcBase.h"
#include <string>
#include <vector>

namespace XG {
namespace Eva {
class EmDrawContext;
class EmTextureContainer;
class IEmSpriteContainer;
}
namespace Game {
namespace Battle { class CharacterFileHandle; }
namespace Menu {
class Talk;

// Talk window that is controlled by the player: loads its sprites, shows the
// pages of a text and reports the selected choice. RTTI names CProc<TalkWin>
// as the only parent; vtable 0x1410cf3f0. The functions from 0x1405f7500 on,
// which fill the texts and start the window, are not recovered. GUESS: method
// and member names.
class TalkWin : public ao::CProc<TalkWin> {
public:
    TalkWin();                         // 0x1405f6e30
    ~TalkWin() override { Release(); }  // inlined in ??_G 0x1405f6f70

    void DrawMessage(Eva::EmDrawContext* context);  // 0x1405f6ff0
    void DrawSprites(Eva::EmDrawContext* context);  // 0x1405f7010
    void Close();                                   // 0x1405f7030
    int IsLoaded() const;                           // 0x1405f7050
    void Load();                                    // 0x1405f7070
    void Release();                                 // 0x1405f70f0
    int IsClosed() const;                           // 0x1405f71a0
    void Func5f7500();                              // 0x1405f7500, unread; called when the window is closed

private:
    void StateLoad(int);                            // 0x1405f71b0
    void StateTalk(int);                            // 0x1405f7290

    Battle::CharacterFileHandle* m_texture_file60;
    Battle::CharacterFileHandle* m_sprite_file68;
    Eva::IEmSpriteContainer* m_sprites70;
    Eva::EmTextureContainer* m_textures78;
    std::vector<std::wstring> m_pages80;
    std::vector<std::wstring> m_choices98;
    std::wstring m_textb0;                          // GUESS: the name; not used in the recovered part
    Talk* m_talkd0;
    int m_paged8;
    int m_selecteddc;                               // -1 = none
};
static_assert(sizeof(TalkWin) == 0xe0, "end of the members");
}}}  // namespace XG::Game::Menu
