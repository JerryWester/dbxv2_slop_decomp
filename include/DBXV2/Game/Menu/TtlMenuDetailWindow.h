#pragma once
#include "Game/Menu/TtlMenuDetailCompWindow.h"

namespace XG {
namespace Game {
namespace Menu {

// A figure with its skills as this window shows it. GUESS: names.
struct TtlFigureInfo {
    enum { SKILL_NUM = 3 };

    TtlFigureInfo() : m_id(-1), m_level(-1), m_unk14(0), m_mark(0), m_bonus() {
        for (int i = 0; i < SKILL_NUM; ++i) m_skills[i] = -1;
    }
    TtlFigureInfo& operator=(const TtlFigureInfo& other) {
        m_id = other.m_id;
        m_level = other.m_level;
        m_unk14 = other.m_unk14;
        for (int i = 0; i < SKILL_NUM; ++i) m_skills[i] = other.m_skills[i];
        m_mark = other.m_mark;
        m_bonus = other.m_bonus;
        return *this;
    }

    int m_id;                 // -1: none
    int m_level;
    int m_skills[SKILL_NUM];
    int m_unk14;              // only the low byte is used
    int m_mark;               // shown when it is not 0
    TtlFigureBonus m_bonus;
};
static_assert(sizeof(TtlFigureInfo) == 0x20, "distance of the next member of the window");

// Shows the values of a figure, one of its skills or an item (DETAILS.iggy,
// vtable 0x141121ad8). GUESS: all other names.
class TtlMenuDetailWindow : public OggyBaseSe {
public:
    enum Mode { kModeItem, kModeFigure, kModeSkill };

    explicit TtlMenuDetailWindow(int mode);  // 0x1408ab750
    ~TtlMenuDetailWindow() override;         // expanded in ??_G 0x1408ab9e0
    void vf09(float elapsed) override;       // 0x1408ac080
    void vf11(Eva::EmDrawContext* ctx) override { OggyBase::vf11(ctx); }

    void SetFigure(const TtlFigureInfo& figure, int is_short, int has_guide);  // 0x1408abac0
    void SetId(int id, int is_short);                                          // 0x1408abce0

private:
    enum State {
        kStateNone,
        kStateStart,
        kStateItem,
        kStateFigure,
        kStateWait,
        kStateLoadItem,
        kStateLoadFigure,
        kStateSkill,
        kStateClose,
        kStateEnd,
        kStateCount
    };
    typedef int (TtlMenuDetailWindow::*StateProc)(float elapsed);

    int ProcNone(float elapsed);        // folded: 0x14001fa10, returns 1
    int ProcStart(float elapsed);       // 0x1408ac0d0
    int ProcClose(float elapsed);       // 0x1408ac230
    int ProcLoadFigure(float elapsed);  // 0x1408ac260
    int ProcFigure(float elapsed);      // 0x1408ac440
    int ProcLoadItem(float elapsed);    // 0x1408ac550
    int ProcItem(float elapsed);        // 0x1408ac710
    int ProcWait(float elapsed);        // folded: 0x14001f590, returns 0
    int ProcSkill(float elapsed);       // folded: 0x14001f590
    int ProcEnd(float elapsed);         // folded: 0x14001fa10

    void UpdateTexts();                 // 0x1408ac730

    enum { MEMBER_ITEM, MEMBER_FIGURE, MEMBER_NUM };

    std::uintptr_t m_members1f0[MEMBER_NUM];  // +0x1f0 functions of the movie
    int m_state;                              // +0x200
    int m_mode;                               // +0x204
    FesReceptionState* m_pictures;            // +0x208, owned
    TtlMenuTexts* m_texts;                    // +0x210, owned
    TtlFigureInfo m_figure;                   // +0x218
    int m_item_picture;                       // +0x238
    int m_is_changed;                         // +0x23c the picture is to be loaded
    int m_skill;                              // +0x240
    StateProc m_procs[kStateCount];           // +0x248
};
static_assert(sizeof(TtlMenuDetailWindow) == 0x2f0, "end of the known members, 16-aligned");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
