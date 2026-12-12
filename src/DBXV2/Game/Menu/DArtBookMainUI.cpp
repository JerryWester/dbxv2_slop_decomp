#include "XG/Heap.h"
#include "Game/Menu/DArtBookMainUI.h"
#include "Game/Common/Message/File.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: helper names. Bodies stay external.
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c82a0(OggyBase* self, int index, int value);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_14066d830(OggyBase* self, int mask, int enabled);
void sub_14066d850(OggyBase* self, int value);

// GUESS: art book data owner; only its message file lookup is used here.
struct DArtBookDataPrefix;
extern DArtBookDataPrefix* dat_141587dd8;
const Common::Message::File* sub_1404c1b90(DArtBookDataPrefix* data, int index);

namespace {
const char* s_files[2] = {"data/ui/iggy/ARTBOOK_TOP.iggy", "data/ui/iggy/ARTBOOK_TOP.iggytex"};
}  // namespace

DArtBookMainUI::DArtBookMainUI(int selected) : OggyBaseSe(2, 7), m_selected1f0(selected) {
    vf03();
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, s_files[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    vf05();
    sub_14066d830(this, 4, 0);
    sub_14066d830(this, 2, 0);
}

void DArtBookMainUI::vf13(const OggyEventPrefix*) {
    sub_14066d830(this, 2, 1);
    sub_14066d830(this, 1, 1);
}

void DArtBookMainUI::vf17(const OggyEventPrefix* event) {
    if (event->value_count >= 1 && static_cast<int>(event->first_number) == 0) {
        m_selected1f0 = static_cast<int>(reinterpret_cast<const EventNumbersPrefix*>(event)->second_number);
    }
}

int DArtBookMainUI::GetSelected() const {
    return m_selected1f0;
}

void DArtBookMainUI::SetValue66D850(int value) {
    sub_14066d850(this, value);
}

void DArtBookMainUI::SetSlot3(int value) {
    sub_1402c82a0(this, 3, value);
}

void DArtBookMainUI::SetSlots4And5(int slot4, int slot5) {
    sub_1402c82a0(this, 4, slot4);
    sub_1402c82a0(this, 5, slot5);
}

void DArtBookMainUI::ClearFlag4() {
    sub_14066d830(this, 4, 0);
}

void DArtBookMainUI::vf09(float elapsed) {
    if (m_ui40 == nullptr) {
        if (!OggyBase::vf07()) {
            return;
        }
        OggyBase::vf08(1, -1, -1);
        const Common::Message::File* messages = sub_1404c1b90(dat_141587dd8, 0);
        const wchar_t* illust = messages->ResolveTextW(L"DAB_BTN_ILLUST", 0);
        const wchar_t* movie = messages->ResolveTextW(L"DAB_BTN_MOVIE", 0);
        sub_1402c82a0(this, 0, m_selected1f0);
        sub_1402c8340(this, 1, illust);
        sub_1402c8340(this, 2, movie);
        sub_1402c82a0(this, 3, 0);
        sub_1402c82a0(this, 6, 0);
    }
    OggyBase::vf09(elapsed);
}
}}}  // namespace XG::Game::Menu
