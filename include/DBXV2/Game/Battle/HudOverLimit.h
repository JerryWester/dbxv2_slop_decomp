#pragma once
#include <string>
#include "Eva/EmMath.h"
#include "Game/Common/Message/TextDraw.h"
#undef interface  // a macro of the Windows headers, a member name in OggyBase.h
#include "Game/Menu/OggyBaseSe.h"

namespace XG {
namespace Game {
namespace Sprite {
class Sprite;
}
namespace Battle {

// Banner of the battle display with the name of a character and a line of text.
// The class name comes from the RTTI. GUESS: member and method names.
class HudOverLimit : public Menu::OggyBaseSe {
public:
    enum Banner { FIRST_BANNER, SECOND_BANNER };  // two sets of sprite nodes

    HudOverLimit();                    // 0x1401db040
    ~HudOverLimit() override;          // 0x1401db520
    void vf09(float elapsed) override;  // 0x1401dc4a0

    void DrawTexts(Eva::EmDrawContext* context);  // 0x1401db6e0
    void DrawSprites();                           // 0x1401db780
    int IsActive() const;                         // 0x1401db8a0
    void Reset();                                 // 0x1401db8b0
    void Bind(void* provider, void* auxiliary);   // 0x1401dbf10
    void Open(int banner, const wchar_t* text, const wchar_t* name);                 // 0x1401dbfc0
    void OpenForCharacter(int banner, const wchar_t* text, int chara, int costume);  // 0x1401dc430
    // 0x1401dc2e0 is not declared: it reaches the save system.

private:
    enum State { CLOSED, OPENING, SHOWN, CLOSING };
    enum { PART_NUM = 4, TEXT_NUM = 2 };
    enum { PART_FRAME, PART_BASE, PART_NAME, PART_TEXT };

    // How a text lies on its sprite node.
    struct Placement {
        Placement() { Clear(); }
        void Clear() {
            text = -1;
            position = Eva::EmMathConst::vZero;
            scale = Eva::EmMathConst::vOne;
            color = Eva::EmMathConst::cOne;
            align_x = 1;
            align_y = 1;
        }
        int text;                // which of the texts, or -1
        Eva::EmVector position;  // +0x10
        Eva::EmVector scale;     // +0x20
        Eva::EmColor color;      // +0x30
        unsigned int align_x;    // +0x40
        unsigned int align_y;    // +0x44
    };
    struct Part {
        Part() : node(-1), is_visible(0), is_used(0) {}
        void Clear() {
            node = -1;
            placement.Clear();
            is_visible = 0;
            is_used = 0;
        }
        int node;
        Placement placement;  // +0x10
        int is_visible;       // +0x60
        int is_used;          // +0x64
    };
    static_assert(sizeof(Part) == 0x70, "HudOverLimit part");
    static const unsigned int kTextKinds[TEXT_NUM];  // 0x140f87b50

    int HasMenuFlagMask(int mask);  // 0x14007d030, folded; belongs to the menu base
    void UpdateTexts();      // 0x1401dbac0
    void Hide();
    void StartOpening();
    void StartShowing();
    void StartClosing();

    Sprite::Sprite* m_sprite;                         // +0x1f0
    Part m_parts[PART_NUM];                           // +0x200
    std::wstring m_strings[TEXT_NUM];                 // +0x3c0
    Common::Message::TextDraw m_texts[TEXT_NUM];      // +0x400
    int m_state;                                      // +0x4b0
    float m_show_time;                                // +0x4b4
    float m_time;                                     // +0x4b8
    float m_text_scale;                               // +0x4bc
};
static_assert(sizeof(HudOverLimit) == 0x4c0, "HudOverLimit");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
