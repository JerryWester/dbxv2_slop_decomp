#include "XG/Heap.h"
#include "Game/Menu/OptionForGallery.h"
#include <cstddef>
#include <cstring>
#include <cwchar>

namespace XG { namespace Game { namespace Menu {
// GUESS: helper names. Bodies stay external.
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_14066d890(OggyBase* self, int first, int second, int third);

// GUESS: name. The 32-byte value a movie function returns.
struct GalleryUiResult {
    int type;
    int unknown04;
    void* unknown08;
    int integer;
    int unknown14;
    void* unknown18;
};
static_assert(sizeof(GalleryUiResult) == 0x20, "UI value size");

namespace {
const char* s_files[2] = {"data/ui/iggy/OPTION_FOR_GALLERY.iggy", "data/ui/iggy/OPTION_FOR_GALLERY.iggytex"};
}  // namespace

OptionForGallery::OptionForGallery()
    : OggyBaseSe(2, 10), m_start1f0(0), m_is_wait1f8(0), m_end200(0), m_is_end_comp208(0), m_set_spin_name210(0),
      m_select_item218(0), m_select_item_prev220(0), m_select_item_next228(0), m_index(0) {
    for (int i = 0; i < 2; ++i) {
        const char* file = s_files[i];
        std::string path;
        path.assign(file, std::strlen(file));
        sub_1402c8040(this, i, path.c_str(), 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf05();
}

// Not matching: retail expands basic_string::assign(const wchar_t*, size_t) and
// its reallocation here. cl does that for a direct call in a loop, as in the
// constructor, but not here.
void OptionForGallery::AddItem(const wchar_t* text) {
    m_items.push_back(std::wstring(text));
}

void OptionForGallery::End() {
    if (m_ui40 != nullptr) {
        m_ui40->interface->set_member(m_ui40, m_end200, nullptr, 0, nullptr);
    }
}

inline int OptionForGallery::CallQuery(std::uintptr_t member) {
    GalleryUiResult result;
    m_ui40->interface->set_member(m_ui40, member, &result, 0, nullptr);
    return result.integer;
}

int OptionForGallery::IsEndComp() {
    if (m_ui40 == nullptr) {
        return 0;
    }
    return CallQuery(m_is_end_comp208);
}

int OptionForGallery::IsWait() {
    if (m_ui40 == nullptr) {
        return 0;
    }
    return CallQuery(m_is_wait1f8);
}

void OptionForGallery::SelectNext() {
    if (m_ui40 != nullptr) {
        m_ui40->interface->set_member(m_ui40, m_select_item_next228, nullptr, 0, nullptr);
        SelectItem((m_index + 1) % m_items.size());
    }
}

void OptionForGallery::SelectPrev() {
    if (m_ui40 != nullptr) {
        m_ui40->interface->set_member(m_ui40, m_select_item_prev220, nullptr, 0, nullptr);
        int count = static_cast<int>(m_items.size());
        SelectItem((m_index - 1 + count) % count);
    }
}

// Retail expands the same body in SelectItem and SetSpinName.
__forceinline void OptionForGallery::CallText(const std::uintptr_t& member, const wchar_t* text) {
    if (m_ui40 != nullptr) {
        wchar_t buffer[0x20];
        sub_1402ab5d0(buffer, 0x20, text);
        Common::OggyUiValuePrefix value;
        value.type = 6;
        value.string = reinterpret_cast<const char*>(buffer);
        value.length = static_cast<int>(std::wcslen(buffer));
        m_ui40->interface->set_member(m_ui40, member, nullptr, 1, &value);
    }
}

void OptionForGallery::SelectItem(int index) {
    if (index >= 0 && static_cast<std::size_t>(index) < m_items.size()) {
        CallText(m_select_item218, m_items[index].c_str());
        m_index = index;
    }
}

void OptionForGallery::SetSpinName(const wchar_t* text) {
    CallText(m_set_spin_name210, text);
}

void OptionForGallery::vf09(float elapsed) {
    if (m_ui40 == nullptr) {
        if (!vf07()) {
            return;
        }
        OggyBase::vf08(1, -1, 0x14);
        sub_14066d890(this, 4, 0, 0);
        m_start1f0 = m_ui40->interface->lookup(m_ui40, "Start");
        m_is_wait1f8 = m_ui40->interface->lookup(m_ui40, "IsWait");
        m_end200 = m_ui40->interface->lookup(m_ui40, "End");
        m_is_end_comp208 = m_ui40->interface->lookup(m_ui40, "IsEndComp");
        m_set_spin_name210 = m_ui40->interface->lookup(m_ui40, "SetSpinName");
        m_select_item218 = m_ui40->interface->lookup(m_ui40, "SelectItem");
        m_select_item_prev220 = m_ui40->interface->lookup(m_ui40, "SelectItemPrev");
        m_select_item_next228 = m_ui40->interface->lookup(m_ui40, "SelectItemNext");
    }
    OggyBase::vf09(elapsed);
}
}}}  // namespace XG::Game::Menu
