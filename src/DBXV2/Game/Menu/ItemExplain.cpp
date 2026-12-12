#include "XG/Heap.h"
#include "Game/Menu/ItemExplain.h"

namespace XG { namespace Game { namespace Menu {
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);

namespace {
const char* s_files[2] = {"data/ui/iggy/ITEMLIST_EXPLAIN.iggy", "data/ui/iggy/ITEMLIST_EXPLAIN.iggytex"};
}  // namespace

ItemExplain::ItemExplain() : OggyBaseSe(2, 2), m_flag1f0(1), m_state(kClosing) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, s_files[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf05();
}

void ItemExplain::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) {
        return;
    }
    const int value = static_cast<int>(reinterpret_cast<const EventNumbersPrefix*>(event)->second_number);
    switch (static_cast<int>(event->first_number)) {
    case 0:
        m_flag1f0 = value != 0;
        break;
    case 1:
        m_state = static_cast<State>(value);
        break;
    }
}

int ItemExplain::IsShown() const {
    return m_state == kOpening || m_state == kOpened;
}

int ItemExplain::IsHidden() const {
    return m_state == kClosing || m_state == kClosed;
}

void ItemExplain::Hide() {
    sub_1402c82a0(this, 1, 0);
}

void ItemExplain::SetText(const wchar_t* text) {
    m_text = text;
    sub_1402c8340(this, 0, m_text.c_str());
}
}}}  // namespace XG::Game::Menu
