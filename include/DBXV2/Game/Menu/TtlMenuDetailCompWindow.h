#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <string>

namespace XG {
namespace Game {
namespace Menu {
class FesReceptionState;

// Texts with pictures of icons that the menus of the figure battle share. GUESS: the
// name and what the arguments are.
struct TtlMenuTexts {
    TtlMenuTexts(int width, int unknown, float scale, int flags);  // 0x140616620

    std::wstring m_texts[55];
};
static_assert(sizeof(TtlMenuTexts) == 0x6e0, "observed allocation");

// What was added to the four values of a figure. GUESS: names.
struct TtlFigureBonus {
    TtlFigureBonus() : m_value0(0), m_value1(0), m_value2(0), m_value3(0) {}
    TtlFigureBonus(const TtlFigureBonus& other) { *this = other; }
    TtlFigureBonus& operator=(const TtlFigureBonus& other) {
        m_value0 = other.m_value0;
        m_value1 = other.m_value1;
        m_value2 = other.m_value2;
        m_value3 = other.m_value3;
        return *this;
    }
    int GetTotal() const { return m_value0 + m_value1 + m_value2 + m_value3; }

    unsigned char m_value0;
    unsigned char m_value1;
    unsigned char m_value2;
    unsigned char m_value3;
};

// A figure as the window shows it. GUESS: names.
struct TtlFigureDetail {
    TtlFigureDetail() : m_id(-1), m_level(-1), m_unk08(-1), m_is_hidden(0), m_mark(0), m_bonus() {}
    int IsHidden() const { return m_id < 0 && m_is_hidden != 0; }

    int m_id;
    int m_level;
    int m_unk08;
    int m_is_hidden;  // its name is replaced by a fixed text
    int m_mark;       // shown when it is not 0
    TtlFigureBonus m_bonus;
};
static_assert(sizeof(TtlFigureDetail) == 0x18, "distance of the two figures");

// Compares the values of two figures (DETAILS_COMP.iggy, vtable 0x1411217e0).
// GUESS: all other names.
class TtlMenuDetailCompWindow : public OggyBaseSe {
public:
    TtlMenuDetailCompWindow();                // 0x1408aa480
    ~TtlMenuDetailCompWindow() override;      // expanded in ??_G 0x1408aa6a0
    void vf09(float elapsed) override;        // 0x1408aa930
    void vf11(Eva::EmDrawContext* ctx) override { OggyBase::vf11(ctx); }

    void sub_1408aa7a0();                     // slot 0 to 2
    void sub_1408aa7b0();                     // slot 0 to 3
    void Open(const TtlFigureDetail& first, const TtlFigureDetail& second);  // 0x1408aa7c0

private:
    enum State { kStateNone, kStateStart, kStateMain, kStateLoad, kStateShow, kStateEnd, kStateCount };
    typedef int (TtlMenuDetailCompWindow::*StateProc)(float elapsed);

    int ProcNone(float elapsed);   // folded: 0x14001fa10, returns 1
    int ProcStart(float elapsed);  // 0x1408aa980
    int ProcShow(float elapsed);   // 0x1408aac10
    int ProcMain(float elapsed);   // 0x1408aac40
    int ProcLoad(float elapsed);   // 0x1408aad00
    int ProcEnd(float elapsed);    // folded: 0x14001fa10

    void RequestPictures();        // 0x1408aadb0
    void UpdateTexts();            // 0x1408aaef0
    void ShowPictures();           // 0x1408ab560

    std::uintptr_t m_members1f0[1];     // +0x1f0 functions of the movie
    int m_state;                        // +0x1f8
    FesReceptionState* m_pictures;      // +0x200, owned
    TtlFigureDetail m_first;            // +0x208
    TtlFigureDetail m_second;           // +0x220
    TtlMenuTexts* m_texts;              // +0x238, owned
    int m_is_second_changed;            // +0x240
    std::wstring m_picture_name;        // +0x248 of the first figure
    StateProc m_procs[kStateCount];     // +0x268
};
static_assert(sizeof(TtlMenuDetailCompWindow) == 0x2d0, "end of the known members, 16-aligned");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
