#pragma once
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/OggyBaseSe.h"
#include <vector>

namespace XG { namespace Game { namespace Menu {

// Dialog that asks for the sort order of an item list (POPUP_SORT.iggy). Its
// owner is ItemList. GUESS: method and member names.
class PopupSort : public OggyBaseSe {
public:
    enum { kKindNum = 20, kOrderNum = 10 };

    PopupSort();
    ~PopupSort() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* ctx) override;
    void vf13(const OggyEventPrefix* event) override;
    void vf14(const OggyEventPrefix* event) override;

    int GetOrder(int* out);   // the picked sort order; returns 0 when there is none
    int IsOpen();
    void Open(int kind);      // offers the sort orders of one item kind
    void Resume();            // GUESS: continues after the dialog was closed

private:
    ButtonGuide* m_guide1f0;    // GUESS: type; optional, never created here
    std::vector<int> m_orders1f8;  // offered sort orders
    int m_selected210;          // index into m_orders1f8, -1 = none
    int m_is_open214;
};
}}}
