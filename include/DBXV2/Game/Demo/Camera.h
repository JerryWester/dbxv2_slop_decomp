#pragma once
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Demo {

// The camera of a cutscene, a member of its player. Partial view: only what
// the commands of the file use; its bodies (0x140375b00-0x14037790f) are not
// read here. GUESS: all names.
class Camera {
public:
    // A place that hangs on a node of a character.
    struct Anchor {
        int m_actor;
        int m_node;
        Eva::EmVector m_offset;  // +0x10
    };

    void sub_140376f40(float x, float y, float z);
    void sub_140376f80(float radians);
    void sub_140377040(int value1, float value2);
    void sub_140377070(int value1, float value2);
    void sub_1403770a0(const Eva::EmVector& place);
    void sub_1403770d0(const char* name);
    void sub_140377320(int value1, int value2, const Eva::EmVector& value3, float value4, float value5, int value6);
    void sub_140377380(int value1, float value2);
    void sub_1403773b0(const Eva::EmVector& place);
    void sub_1403773e0(float value1, int value2);

    unsigned char m_unknown00[0xc0];
    Anchor m_anchorc0;  // used in place of sub_1403773b0
    Anchor m_anchore0;  // used in place of sub_1403770a0
};

}  // namespace Demo
}  // namespace Game
}  // namespace XG
