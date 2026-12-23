#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "Game/Common/Message/TextDraw.h"
#include "Game/Common/SamplerManager.h"
#include "Eva/EmMath.h"
#include <cstddef>
#include <stdexcept>  // std::wstring without <string>, see docs/matching_idioms.md

namespace XG {
namespace Eva {
class EmDrawContext;
class EmTextureContainer;
class IEmSpriteContainer;
}
namespace Game {
namespace Sprite { class Sprite; }
namespace Menu {
// Talk window with the text, the name and the face of a character, and up to
// five choices. RTTI names Menu::OggyBaseSe as the only parent; vtable
// 0x1410cf220. GUESS: method and member names and argument meanings.
class Talk : public OggyBaseSe {
public:
    enum { kSpriteCount = 19, kChoiceCount = 5, kTextCount = 7 };
    // SetState: requests of the caller, cleared in every frame.
    enum StateMask {
        kMaskDecide = 1,
        kMaskCancel = 2,
        kMaskPrevious = 4,
        kMaskNext = 8,
        kMaskStart = 0x10,
        kMaskClose = 0x20,
        kMaskNextPage = 0x40,
        kMaskNoPageMark = 0x80,
        kMaskNoCancel = 0x100,
        kMaskHidden = 0x200
    };
    enum Phase { kPhaseClosed, kPhaseOpening, kPhaseOpen, kPhaseClosing };

    Talk();                            // 0x1405f3ff0
    ~Talk() override;                  // 0x1405f4290, ??_G 0x1405f43a0
    void vf03() override;              // 0x1405f4e60
    void vf04() override;              // 0x1405f4d80
    void vf09(float elapsed) override;  // 0x1405f57c0
    void vf17(const OggyEventPrefix* event) override {}

    void BindSprite(int index, Eva::IEmSpriteContainer* sprites, Eva::EmTextureContainer* textures);  // 0x1405f51a0
    void SetText(const wchar_t* text);                     // 0x1405f5120
    void SetChoice(int index, const wchar_t* text);        // 0x1405f5180
    void Start(int page_count, int style, int chara, int costume, int choice_count, int no_cancel, const wchar_t* name,
               Eva::EmTextureContainer* faces, int face, int portrait, int hide_name,
               int hide_window);                           // 0x1405f5420
    void Close();                                          // 0x1405f4d50
    int GetPage() const;                                   // 0x1405f4e10
    int GetSelected();                                     // 0x1405f4e20, -1 until the window is closed
    int GetPhase() const;                                  // 0x1405f4e50
    void CallTextCb5c0(int index);                         // 0x1405f44c0, address-named forwarding
    void DrawFace(Eva::EmDrawContext* context);            // 0x1405f44e0
    void DrawMessage(Eva::EmDrawContext* context);         // 0x1405f4a80
    void DrawSprites(Eva::EmDrawContext* context);         // 0x1405f4b20
    void PlaceText(Common::Message::TextDraw* text);       // 0x1405f5050
    void SetState(int mask, int enabled) { SetStateMask(mask, enabled); }

private:
    void Reset();                                          // 0x1405f4f30
    void SelectChoice(int index);                          // 0x1405f5bc0
    void ConfigureText(Common::Message::TextDraw* text, int sprite, const wchar_t* value, unsigned int kind,
                       unsigned int word28, unsigned int word74, unsigned int fallback_value);  // 0x1405f5ee0
    int IsWaiting();                                       // 0x1405f6010
    void PlaceTextOnSprite(Common::Message::TextDraw* text, int sprite, const Eva::EmVector& position, float alpha,
                           const Eva::EmVector& scale, float size);  // 0x1405f6040
    void SetTextAt(int index, const wchar_t* text, bool plain);      // 0x1405f6270
    void StartClosing();                                   // 0x1405f6330
    int UpdateChoices();                                   // 0x1405f6430, 1 when the decision was shown
    void UpdateOpen();                                     // 0x1405f6710
    void UpdateOpening();                                  // 0x1405f6bd0
    void RefreshText(Common::Message::TextDraw* text, int sprite, const Eva::EmVector& position, float alpha,
                     const Eva::EmVector& scale, float size);  // 0x1405f6db0
    int IsSelectable() const;

    // Sprites: 0 window, 1 its shadow, 2 name, 3 text, 4..8 choices, 9..13
    // their movement, 14 and 15 selected and other choice text, 16 movement of
    // the window, 17 face, 18 mark for the next page.
    Sprite::Sprite* m_sprites1f0[kSpriteCount];
    int m_parts288[kSpriteCount];  // node of each sprite, -1 = none
    int m_selected2d4;
    int m_phase2d8;
    Eva::EmVector m_offset2e0;
    Eva::EmVector m_position2f0;
    Eva::EmVector m_scale300;
    Eva::EmColor m_color310;
    Eva::EmVector m_choice_positions320[kChoiceCount];
    Eva::EmColor m_choice_colors370[kChoiceCount];
    Eva::EmVector m_face_position3c0;
    int m_page3d0;
    int m_page_count3d4;
    int m_chara3d8;
    int m_choice_count3dc;
    // 0 name, 1 text, 2..6 choices.
    std::wstring m_texts3e0[kTextCount];
    Common::Message::TextDraw m_text_draws4c0[kTextCount];
    int m_is_visible728[kTextCount];
    int m_has_text744[kTextCount];
    int m_face760;
    Eva::EmTextureContainer* m_faces768;
    int m_portrait770;  // used without m_faces768
    Common::SamplerManager m_samplers778;
    unsigned int m_wait790;
    int m_hide_window794;
    float m_saved_x798;
};
static_assert(sizeof(Talk) == 0x7a0, "allocation in AutoTalk::StateSetup");
}}}  // namespace XG::Game::Menu
