#include "XG/Heap.h"
#include "Game/Menu/PopupPhotoUI.h"
#include <cstring>
#include <cwchar>

namespace XG { namespace Game { namespace Menu {
// GUESS: helper names. Bodies stay external.
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c82a0(OggyBase* self, int index, int value);
void sub_1402c83e0(OggyBase* self, int first, int second);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
void sub_14066d620(OggyBase* self, const char* path, int flags);
void sub_14066d830(OggyBase* self, int mask, int enabled);
void sub_14066d890(OggyBase* self, int first, int second, int third);

namespace {
const char* s_files[2] = {"data/ui/iggy/photo/POPUP_PHOTO_LOBBY.iggy", "data/ui/iggy/photo/POPUP_PHOTO_LOBBY.iggytex"};

// GUESS: name. 32-byte argument of a movie function.
struct PopupPhotoUiValue {
    int type;
    int unknown04;
    void* unknown08;
    union {
        double number;
        const wchar_t* text;
    };
    int length;
};
static_assert(sizeof(PopupPhotoUiValue) == 0x20, "UI value size");

// GUESS: name. Event view with the nine numbers sent by send_setting.
struct PopupPhotoEvent {
    struct Argument {
        unsigned char unknown00[0x10];
        double number;
        unsigned char unknown18[8];
    };
    const char* name;
    void* unknown08;
    int value_count;
    int unknown14;
    Argument arguments[9];
};
}  // namespace

PopupPhotoUI::PopupPhotoUI(const PopupPhotoSetup* setup)
    : OggyBaseSe(2, 1), m_changed21c(0), m_set_title_text220(0), m_set_button_num228(0), m_set_spin_num230(0),
      m_set_button_text238(0), m_set_spin_text240(0), m_set_select_spin248(0) {
    vf03();
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, s_files[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/photo_text", 1);
    vf05();
    sub_14066d830(this, 4, 0);
    sub_14066d830(this, 2, 0);
    m_setup1f0 = setup;
    for (int i = 0; i < 9; ++i) {
        m_values1f8[i] = m_setup1f0->selected[i];
    }
}

void PopupPhotoUI::vf17(const OggyEventPrefix* event) {
    const PopupPhotoEvent* view = reinterpret_cast<const PopupPhotoEvent*>(event);
    if (view->value_count >= 1 && std::strcmp(view->name, "send_setting") == 0) {
        for (int i = 0; i < 9; ++i) {
            m_values1f8[i] = static_cast<int>(view->arguments[i].number);
        }
        m_changed21c = 1;
    }
}

int PopupPhotoUI::TakeValue(unsigned int index) {
    m_changed21c = 0;
    if (index >= 9) {
        return 0;
    }
    return m_values1f8[index];
}

void PopupPhotoUI::vf09(float elapsed) {
    if (m_ui40 == nullptr) {
        if (!OggyBase::vf07()) {
            return;
        }
        OggyBase::vf08(1, -1, -1);
        sub_14066d890(this, 3, 0, 0);
        Common::OggyUiPrefix* ui = m_ui40;
        m_set_title_text220 = ui->interface->lookup(ui, "SetTitleText");
        m_set_button_num228 = ui->interface->lookup(ui, "SetButtonNum");
        m_set_spin_num230 = ui->interface->lookup(ui, "SetSpinNum");
        m_set_button_text238 = ui->interface->lookup(ui, "SetButtonText");
        m_set_spin_text240 = ui->interface->lookup(ui, "SetSpinText");
        m_set_select_spin248 = ui->interface->lookup(ui, "SetSelectSpin");
        SetupMovie();
        sub_1402c82a0(this, 0, 1);
    }
    OggyBase::vf09(elapsed);
}

void PopupPhotoUI::SetupMovie() {
    PopupPhotoUiValue values[3];
    Common::OggyUiPrefix* ui = m_ui40;
    values[0].type = 6;
    values[0].text = sub_14066d170(this, m_setup1f0->title, 0, 0);
    values[0].length = static_cast<int>(std::wcslen(values[0].text));
    ui->interface->set_member(ui, m_set_title_text220, nullptr, 1, values);
    values[0].type = 4;
    values[0].number = m_setup1f0->button_count;
    ui->interface->set_member(ui, m_set_button_num228, nullptr, 1, values);
    for (int i = 0; i < m_setup1f0->button_count; ++i) {
        values[0].type = 4;
        values[0].number = i;
        values[1].type = 6;
        values[1].text = sub_14066d170(this, m_setup1f0->button_keys[i], 0, 0);
        values[1].length = static_cast<int>(std::wcslen(values[1].text));
        ui->interface->set_member(ui, m_set_button_text238, nullptr, 2, values);
        values[0].type = 4;
        values[0].number = i;
        values[1].type = 4;
        values[1].number = m_setup1f0->spin_counts[i];
        ui->interface->set_member(ui, m_set_spin_num230, nullptr, 2, values);
        for (int j = 0; j < m_setup1f0->spin_counts[i]; ++j) {
            values[0].type = 4;
            values[0].number = i;
            values[1].type = 4;
            values[1].number = j;
            values[2].type = 6;
            values[2].text = sub_14066d170(this, m_setup1f0->spin_keys[i][j], 0, 0);
            values[2].length = static_cast<int>(std::wcslen(values[2].text));
            ui->interface->set_member(ui, m_set_spin_text240, nullptr, 3, values);
        }
        values[0].type = 4;
        values[0].number = i;
        values[1].type = 4;
        values[1].number = m_setup1f0->selected[i];
        ui->interface->set_member(ui, m_set_select_spin248, nullptr, 2, values);
    }
}
}}}  // namespace XG::Game::Menu
