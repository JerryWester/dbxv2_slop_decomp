#pragma once
#include "ao/CProcBase.h"
#include <vector>  // also std::wstring, without <string>: docs/matching_idioms.md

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

// Talk window that needs no input: loads its sprites, shows one text and
// removes the window when it has closed. RTTI names CProc<AutoTalk> as the
// only parent. GUESS: method and member names.
class AutoTalk : public ao::CProc<AutoTalk> {
public:
    AutoTalk();                                       // 0x1404ddc90
    ~AutoTalk() override { Release(); }               // inlined in ??_G 0x1404dddc0

    void DrawMessage(Eva::EmDrawContext* context);       // 0x1404dde30
    void DrawSprites(Eva::EmDrawContext* context);    // 0x1404dde80
    void Close();                                     // 0x1404dded0
    int IsLoaded() const;                             // 0x1404ddef0
    void Load(int chara, int unknown, int with_face); // 0x1404ddf20
    void Release();                                   // 0x1404de0f0
    int IsClosed() const;                             // 0x1404de1c0
    void DeleteTalk();                                // 0x1404de440
    void SetTextCount(unsigned int count);            // 0x1404de500
    void SetText(const wchar_t* text);                // 0x1404de520
    void Open();                                      // 0x1404de690

private:
    void StateLoad(int);                              // 0x1404de1d0
    void StateTalk(int);                              // 0x1404de320

    Battle::CharacterFileHandle* m_texture_file60;
    Battle::CharacterFileHandle* m_sprite_file68;
    Battle::CharacterFileHandle* m_face_file70;
    Eva::IEmSpriteContainer* m_sprites78;
    Eva::EmTextureContainer* m_textures80;
    Eva::EmTextureContainer* m_face88;
    std::vector<std::wstring> m_texts90;              // only the first is used
    Talk* m_talka8;
    int m_is_text_changedb0;
    int m_charab4;
    int m_unknownb8;                                  // passed on to Talk::Start
    int m_has_facebc;
};
static_assert(sizeof(AutoTalk) == 0xc0, "end of the members");
}}}  // namespace XG::Game::Menu
