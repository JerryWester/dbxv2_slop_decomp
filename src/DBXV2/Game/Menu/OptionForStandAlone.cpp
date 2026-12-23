#include "XG/Heap.h"
#include "Game/Menu/OptionForStandAlone.h"
#include <cstddef>
#include <cstring>
#include <cwchar>

namespace XG { namespace Game { namespace Menu {
// GUESS: helper names. Bodies stay external.
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
void sub_14066d620(OggyBase* self, const char* path, int flags);
void sub_14066d890(OggyBase* self, int first, int second, int third);

namespace {
const char* s_files[2] = {"data/ui/iggy/OPTION_FOR_STANDALONE.iggy", "data/ui/iggy/OPTION_FOR_STANDALONE.iggytex"};
// GUESS: name. Message keys used by SetTexts.
const wchar_t* s_text_keys[4] = {L"OPT_STR_03_008", L"OPT_CMN_03_000", L"OPT_CMN_03_001", L"OPT_TXT_12_000"};
}  // namespace

OptionForStandAlone::OptionForStandAlone()
    : OggyBaseSe(2, 10), m_start1f0(0), m_is_wait1f8(0), m_end200(0), m_is_end_comp208(0), m_set_spin_name210(0),
      m_select_item218(0), m_select_item_prev220(0), m_select_item_next228(0),
      m_set_title_name230(0), m_index(0) {
    for (int i = 0; i < 2; ++i) {
        const char* file = s_files[i];
        std::string path;
        path.assign(file, std::strlen(file));
        sub_1402c8040(this, i, path.c_str(), 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/option_text", 1);
    OggyBase::vf05();
}

// Not matching: retail expands basic_string::assign(const wchar_t*, size_t) and
// its reallocation here. cl does that for a direct call in a loop, as in the
// constructor, but not here.
void OptionForStandAlone::AddItem(const wchar_t* text) {
    m_items.push_back(std::wstring(text));
}

// Retail expands the same body in SelectItem and twice in SetTexts.
template <std::size_t Count>
__forceinline void OptionForStandAlone::CallText(const std::uintptr_t& member, const wchar_t* text) {
    if (m_ui40 != nullptr) {
        wchar_t buffer[Count];
        sub_1402ab5d0(buffer, Count, text);
        Common::OggyUiValuePrefix value;
        value.type = 6;
        value.string = reinterpret_cast<const char*>(buffer);
        value.length = static_cast<int>(std::wcslen(buffer));
        m_ui40->interface->set_member(m_ui40, member, nullptr, 1, &value);
    }
}

void OptionForStandAlone::SetTexts() {
    CallText<0x100>(m_set_title_name230, sub_14066d170(this, s_text_keys[3], 0, 0));
    CallText<0x20>(m_set_spin_name210, sub_14066d170(this, s_text_keys[0], 0, 0));
    AddItem(sub_14066d170(this, s_text_keys[1], 0, 0));
    AddItem(sub_14066d170(this, s_text_keys[2], 0, 0));
}

void OptionForStandAlone::SelectNext() {
    if (m_ui40 != nullptr) {
        m_ui40->interface->set_member(m_ui40, m_select_item_next228, nullptr, 0, nullptr);
        SelectItem((m_index + 1) % m_items.size());
    }
}

void OptionForStandAlone::SelectPrev() {
    if (m_ui40 != nullptr) {
        m_ui40->interface->set_member(m_ui40, m_select_item_prev220, nullptr, 0, nullptr);
        int count = static_cast<int>(m_items.size());
        SelectItem((m_index - 1 + count) % count);
    }
}

void OptionForStandAlone::SelectItem(int index) {
    if (index >= 0 && static_cast<std::size_t>(index) < m_items.size()) {
        CallText<0x20>(m_select_item218, m_items[index].c_str());
        m_index = index;
    }
}

void OptionForStandAlone::vf09(float elapsed) {
    if (m_ui40 == nullptr) {
        if (!vf07()) {
            return;
        }
        OggyBase::vf08(1, -1, -1);
        sub_14066d890(this, 4, 0, 0);
        m_start1f0 = m_ui40->interface->lookup(m_ui40, "Start");
        m_is_wait1f8 = m_ui40->interface->lookup(m_ui40, "IsWait");
        m_end200 = m_ui40->interface->lookup(m_ui40, "End");
        m_is_end_comp208 = m_ui40->interface->lookup(m_ui40, "IsEndComp");
        m_set_spin_name210 = m_ui40->interface->lookup(m_ui40, "SetSpinName");
        m_select_item218 = m_ui40->interface->lookup(m_ui40, "SelectItem");
        m_select_item_prev220 = m_ui40->interface->lookup(m_ui40, "SelectItemPrev");
        m_select_item_next228 = m_ui40->interface->lookup(m_ui40, "SelectItemNext");
        m_set_title_name230 = m_ui40->interface->lookup(m_ui40, "SetTitleName");
    }
    OggyBase::vf09(elapsed);
}
}}}  // namespace XG::Game::Menu
