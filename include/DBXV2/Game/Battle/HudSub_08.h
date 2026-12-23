#pragma once
#include "Eva/EmMath.h"
#include "Game/Common/Message/TextDraw.h"
#include "Game/Sprite/Sprite.h"
#include <list>
#include <string>

namespace XG { namespace Game { namespace Battle {

// Log of the last attacks with the icons of their inputs, a member of
// HudCockpit (+0x19c30). No RTTI. GUESS: method, member and argument names.
class HudSub_08 {
public:
    HudSub_08();   // 0x1401ccff0
    ~HudSub_08();  // 0x1401cd0a0

    void DrawLines(Eva::EmDrawContext* context);  // 0x1401cd420
    void DrawFrame();                            // 0x1401cd4e0
    void Reset();                                // 0x1401cd5e0
    void Clear();                                // 0x1401cd820
    // Finds the icon for an attack and adds a line for it.
    void AddAttack(int category, int unused3, int attack, int type, int count, int flags, int unused8, int lever,
                   unsigned int buttons, int plain, int hidden, int repeat, const char* skill);  // 0x1401cd8f0
    void SetSprite(int index, void* provider, void* auxiliary, int part);  // 0x1401ce320
    void Show();                                                          // 0x1401ce3e0

private:
    enum { kSprites = 2, kLines = 14 };
    enum { kFlagHidden = 1 };

    struct Line {
        int icon;
        int arrow;
        int attack;
        int type;
    };
    // GUESS: the size of the icons in a text. Its only caller, 0x1401ce4f0, is unread.
    struct IconSize {
        std::wstring GetArrow(int direction) const;  // 0x1401cd150
        int width;
        int offset;
    };

    void Release();                                                                      // 0x1401cd560
    void AddLine(int icon, int arrow, int attack, int type, int count, int repeat);  // 0x1401d0150
    void sub_1401ce4f0(std::wstring* text, int icon, int arrow);  // declared only, unread

    static const int kParts[kSprites];  // 0x140f871d8
    static int s_dropped;               // 0x141581654, lines dropped so far, modulo 14

    int m_flags00;
    Sprite::Sprite* m_sprites08[kSprites];
    int m_parts18[kSprites];
    int m_unknown20;
    Common::Message::TextDraw m_texts28[kLines];
    int m_next4f8;  // text for the next line
    float m_alpha4fc;
    std::list<Line> m_lines500;
    int m_attack510;  // of the last line
    int m_count514;
};
static_assert(sizeof(HudSub_08) == 0x518, "member of the cockpit");
}}}
