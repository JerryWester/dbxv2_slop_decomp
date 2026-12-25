#pragma once
#include "Game/Menu/OggyBase.h"

namespace XG {
namespace Game {
namespace Menu {

// GUESS: names. What the owner of a CharaBg asks for (0x18 bytes, copied whole).
struct CharaBgParam {
    int m_light00;     // two values for the scene, +0x38 and +0x3c there
    int m_light04;
    int m_isLoading08;  // sets menu flag 3 until the scene is loaded, and again at the end
    int m_isShown0c;    // the figure is visible
    float m_x10;        // position for the scene
    float m_y14;
};
static_assert(sizeof(CharaBgParam) == 0x18, "copied by the constructor");

// Background with one figure behind the edit menus (vtable 0x1410dff48).
// GUESS: names of methods and members.
class CharaBg : public OggyBase {
public:
    explicit CharaBg(const CharaBgParam& param);  // 0x14065a2b0
    ~CharaBg() override;                          // expanded in ??_G 0x14065a390
    void vf09(float elapsed) override;            // 0x14065a4f0
    void vf11(Eva::EmDrawContext*) override {}

    int IsLoaded() const;     // 0x14065a460
    void Close();             // 0x14065a4a0
    void SetShown(int shown);  // 0x14065a4d0

private:
    void sub_14065a640();  // adds the figure; uses the save data, not read
    int StartFadeOut();    // 0x14065a8c0
    void UpdateFigure();   // 0x14065a960

    unsigned char m_unk1d8[8];  // +0x1d8, not set by the constructor
    CharaBgParam m_param1e0;  // +0x1e0
    int m_figure1f8;          // +0x1f8, -1 for none
    int m_isLookSet1fc;       // +0x1fc
    int m_isCameraSet200;     // +0x200
    int m_isCameraDirty204;   // +0x204
    int m_isFadeOutQueued208;  // +0x208
    int m_isFigureKept20c;    // +0x20c, the figure belongs to somebody else
};
static_assert(sizeof(CharaBg) == 0x210, "last member at +0x20c");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
