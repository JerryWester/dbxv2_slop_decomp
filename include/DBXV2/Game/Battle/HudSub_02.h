#pragma once
#include "Eva/EmMath.h"
#include "Game/Sprite/Sprite.h"

namespace XG { namespace Game {
namespace Sound { class Handle; }
namespace Battle {

// The cursor on the target of the player, a member of HudCockpit (+0x04450):
// the cursor with a count next to it, marks around it and lines to it.
// No RTTI. GUESS: method and member names.
class HudSub_02 {
public:
    enum Kind { kKind0, kKind1, kKind2, kKind3, kKind5 = 5, kKind6 };
    enum { kMarks = 8, kLines = 5 };

    HudSub_02();   // 0x1401c4d90
    ~HudSub_02();  // 0x1401c51d0

    void Stop();         // 0x1401c51f0
    void Draw();         // 0x1401c5530
    int GetTarget();     // 0x1401c5910, -1 for kKind2
    void Reset();        // 0x1401c5930
    // The positions are those on the screen and those in the world.
    void SetLine(int unused, int index, const Eva::EmVector& from, const Eva::EmVector& to,
                 const Eva::EmVector& from_world, const Eva::EmVector& to_world, int is_hidden, int flag,
                 int is_faded);  // 0x1401c5ac0
    void SetCursor(int kind, int target, int part, int is_marked, int count, const Eva::EmVector& position,
                   int is_hidden);  // 0x1401c5db0
    void SetMark(int unused, int index, int node, int is_hidden, const Eva::EmVector& from, const Eva::EmVector& to,
                 const Eva::EmVector& from_world, const Eva::EmVector& to_world);  // 0x1401c6180
    void SetSprite(int index, void* provider, void* auxiliary, int node);          // 0x1401c63f0
    void Update(float elapsed);                                                    // 0x1401c64b0

private:
    enum {
        kCursor = 0,
        kCursorMark = 1,
        kFirstMark = 2,
        kFirstLine = 10,  // two sprites for each line
        kCountBase = 20,
        kCountOnes = 21,
        kCountTens = 22,
        kSprites = 23,
    };
    enum { kMaxAlpha = 255, kAlphaStep = 10 };
    enum { kCueCursor = 125, kCueLine = 126 };

    struct Cursor {
        Cursor()
            : target(-1), part(-1), position(Eva::EmMathConst::vZero), kind(kKind0), count(0), ones(0.0f), tens(0.0f), is_marked(0) {}
        int target;
        int part;
        Eva::EmVector position;
        int kind;
        int count;
        float ones;
        float tens;
        int is_marked;
    };
    struct Mark {
        Mark() : is_hidden(0), angle(0.0f), position(Eva::EmMathConst::vZero), node(-1) {}
        int is_hidden;
        float angle;
        Eva::EmVector position;
        int node;
    };
    struct Line {
        Line() : angle(0.0f), position(Eva::EmMathConst::vZero), node0(-1), node1(-1), flag(0), alpha(1.0f) {}
        float angle;
        Eva::EmVector position;
        int node0;
        int node1;
        int flag;
        float alpha;
    };

    void Release();            // 0x1401c5890
    void SetCount(int count);  // 0x1401c6ef0

    Sprite::Sprite* m_sprites000[kSprites];
    int m_nodes0b8[kSprites];
    Cursor m_cursor120;
    Mark m_marks160[kMarks];
    Line m_lines2e0[kLines];
    int m_opaque3d0;    // only cleared
    float m_wait3d4;    // before the cursor fades
    int m_goalAlpha3d8;
    int m_alpha3dc;
    Sound::Handle* m_sound3e0;
};
static_assert(sizeof(HudSub_02) == 0x3f0, "HudSub_02");
}}}
