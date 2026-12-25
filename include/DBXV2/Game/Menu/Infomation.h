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
namespace Menu {

// The panel of the battle display for the messages of a quest
// (Quest::QuestInfomationWindow): a line of text with the name of a speaker, or
// without one. It opens, stays for three seconds and closes. Laid out like
// Battle::HudOverLimit, whose equal functions are folded with it. The class name
// comes from the RTTI (vtable 0x1410b7d48). GUESS: member and method names.
class Infomation : public OggyBaseSe {
public:
    enum Type { WITHOUT_SPEAKER, WITH_SPEAKER };  // two sets of sprite nodes

    Infomation();                      // 0x14053a4c0
    ~Infomation() override;            // 0x14053a9a0
    void vf09(float elapsed) override;  // 0x14053b160

    int IsActive() const;                         // 0x1401db8a0 (folded)
    void Close();                                 // 0x14053ab60
    void Open(int type, const wchar_t* text, const wchar_t* name);                 // 0x14053ac10
    void Open(int type, const wchar_t* text);                                      // 0x14053af40
    void OpenForPlayer(int type, const wchar_t* text, int player);                 // 0x14053af60, unread
    void OpenForCharacter(int type, const wchar_t* text, int chara, int costume);  // 0x14053b0f0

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
    static_assert(sizeof(Part) == 0x70, "Infomation part");
    static const unsigned int kTextKinds[TEXT_NUM];  // 0x1410b7c98

    void UpdateTexts();      // 0x1401dbac0 (folded)
    void Hide();
    void StartOpening();
    void StartShowing();

    Sprite::Sprite* m_sprite;                         // +0x1f0
    Part m_parts[PART_NUM];                           // +0x200
    std::wstring m_strings[TEXT_NUM];                 // +0x3c0
    Common::Message::TextDraw m_texts[TEXT_NUM];      // +0x400
    int m_state;                                      // +0x4b0
    float m_show_time;                                // +0x4b4
    float m_time;                                     // +0x4b8
    float m_text_scale;                               // +0x4bc
};
static_assert(sizeof(Infomation) == 0x4c0, "Infomation");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
