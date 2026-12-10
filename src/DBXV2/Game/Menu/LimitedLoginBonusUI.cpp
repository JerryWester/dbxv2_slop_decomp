#include "XG/Heap.h"
#include "Game/Menu/LimitedLoginBonusUI.h"
#include "Game/Menu/LoginBonus.h"
#include "Game/Common/FileSystemAccess.h"
#include "XG/OggyDataValues.h"
#include <cstring>

// These public instantiation boundaries are observed in the original caller.
namespace std {
extern template vector<XG::Game::Menu::LimitedBonusDay>::vector(const vector&);
// The public noexcept destructor inlines this external cleanup provider.
extern template void vector<XG::Game::Menu::LimitedBonusDay>::_Tidy();
extern template basic_string<wchar_t>::basic_string(const wchar_t*);
// The text-state array callback is the shared external string destructor.
extern template basic_string<wchar_t>::~basic_string();
}

namespace {
struct FileReadyPrefix {
    struct Interface {
        void* unknown_slot0;
        int (*ready)(FileReadyPrefix* self);
    };
    const Interface* interface;
};
inline int FileReady(XG::Game::Battle::CharacterFileHandle* handle) {
    auto* prefix = reinterpret_cast<FileReadyPrefix*>(handle);
    return prefix->interface->ready(prefix);
}
}

namespace XG { namespace Game { namespace Menu {
extern const char* const g_limited_login_ui_resources[2];
extern const char* const g_limited_login_ui_members[20];
extern const char g_limited_login_ui_message_file[];
extern const wchar_t* const g_limited_login_format0;
extern const wchar_t* const g_limited_login_format1;
extern const char g_limited_login_message0[];
extern const char g_limited_login_message1[];

void sub_1402c8040(Common::OggyBase* self, int index, const char* path,
                  int first, int second);
void sub_1402c83e0(Common::OggyBase* self, int first, int second);
void sub_14066d620(OggyBase* self, const char* path, int flags);
void sub_14066d830(OggyBase* self, int mask, int enabled);
void sub_14066dbd0(OggyBase* self);
void sub_140561a20(LimitedLoginBonusUI* self, int index);
void sub_140561af0(LimitedLoginBonusUI* self);
void sub_140560ca0(LimitedLoginBonusUI* self, int value);
void sub_140560ea0(LimitedLoginBonusUI* self, int first, int second);
LimitedBonusVisualPrefix* sub_1405615c0(LimitedLoginBonusUI* self,
                                      Battle::CharacterFileHandle* handle);
void sub_14066d890(OggyBase* self, int first, int second, int third);
const wchar_t* sub_14066d170(OggyBase* self, const char* key,
                            std::uintptr_t first, std::uintptr_t second);
void sub_1401be840(wchar_t* output, std::size_t count, const wchar_t* format, ...);
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);
void sub_140617940(const LimitedBonusDatePrefix* date, wchar_t* output, int count);

LimitedLoginBonusUI::LimitedLoginBonusUI(const LimitedBonusInfo& info, int option)
    : OggyBaseSe(2, 1), m_info290(info), m_visible_count2e0(0), m_value2e4(-1),
      m_selected2e8(0), m_scroll2ec(0), m_option2f0(option), m_text2f8(nullptr),
      m_file300(nullptr), m_visual308(nullptr), m_file310(nullptr),
      m_visual318(nullptr), m_file320(nullptr), m_visual328(nullptr) {
    Common::OggyBase::vf03();
    for (int index = 0; index < 2; ++index)
        sub_1402c8040(this, index, g_limited_login_ui_resources[index], 1, 1);
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, g_limited_login_ui_message_file, 1);
    OggyBase::vf05();
    sub_14066d830(this, 4, 0);
    sub_14066d830(this, 2, 0);
    std::memset(m_members1f0, 0, sizeof(m_members1f0));
    sub_140561a20(this, 0);
    sub_140561a20(this, 1);
    sub_140561a20(this, 2);
    m_text2f8 = XG_NEW LoginBonusTextState(32, 4, 1.0f, 0);
}

LimitedLoginBonusUI::~LimitedLoginBonusUI() {
    if (m_visual308 != nullptr) {
        m_visual308->interface->release(m_visual308);
        m_visual308 = nullptr;
    }
    if (m_file300 != nullptr) {
        Common::ReleaseFile(m_file300);
        m_file300 = nullptr;
    }
    if (m_visual318 != nullptr) {
        m_visual318->interface->release(m_visual318);
        m_visual318 = nullptr;
    }
    if (m_file310 != nullptr) {
        Common::ReleaseFile(m_file310);
        m_file310 = nullptr;
    }
    if (m_visual328 != nullptr) {
        m_visual328->interface->release(m_visual328);
        m_visual328 = nullptr;
    }
    if (m_file320 != nullptr) {
        Common::ReleaseFile(m_file320);
        m_file320 = nullptr;
    }
    if (m_text2f8 != nullptr) {
        delete m_text2f8;
        m_text2f8 = nullptr;
    }
    std::memset(m_members1f0, 0, sizeof(m_members1f0));
    sub_14066dbd0(this);
    Common::OggyBase::vf04();
}

void LimitedLoginBonusUI::vf03() {
    m_info290.selected_day = m_info290.requested_day;
    if (static_cast<std::size_t>(m_info290.requested_day) > m_info290.days.size())
        m_info290.selected_day = static_cast<int>(m_info290.days.size());
    if (m_info290.days.size() < 7)
        m_visible_count2e0 = static_cast<int>(m_info290.days.size());
    else
        m_visible_count2e0 = 7;

    int selected = m_info290.selected_day - 1;
    int last = static_cast<int>(m_info290.days.size()) - 1;
    m_scroll2ec = 0;
    if (last != 6 && selected >= 6 &&
        (m_scroll2ec = selected - m_visible_count2e0 + 2) > 0) {
        if (selected == last) {
            m_selected2e8 = m_visible_count2e0 - 1;
            m_scroll2ec = selected - m_visible_count2e0 + 1;
        } else {
            m_selected2e8 = m_visible_count2e0 - 2;
        }
        if (m_info290.selected_day > last - 1) sub_140560ca0(this, 0);
    } else {
        m_selected2e8 = selected;
        if (m_ui40 != nullptr) {
            OggyDataValues values(1);
            values.SetInt(0, 0);
            auto* interface = m_ui40->interface;
            interface->set_member(m_ui40, m_members1f0[13], nullptr,
                                  values.GetCount(), values.GetData());
        }
        if (last <= m_visible_count2e0 - 1) sub_140560ca0(this, 0);
    }

    wchar_t first_line[256];
    sub_1401be840(first_line, 256, g_limited_login_format0, m_info290.value28);
    {
        std::wstring text(first_line);
        if (m_ui40 != nullptr) {
            OggyDataValues values(1);
            values.SetWideString(0, text.c_str());
            auto* interface = m_ui40->interface;
            interface->set_member(m_ui40, m_members1f0[1], nullptr,
                                  values.GetCount(), values.GetData());
        }
    }
    wchar_t second_line[256];
    sub_1401be840(second_line, 256, g_limited_login_format1, m_info290.value2c);
    {
        std::wstring text(second_line);
        if (m_ui40 != nullptr) {
            OggyDataValues values(1);
            values.SetWideString(0, text.c_str());
            auto* interface = m_ui40->interface;
            interface->set_member(m_ui40, m_members1f0[2], nullptr,
                                  values.GetCount(), values.GetData());
        }
    }
    {
        std::wstring text(sub_14066d170(this, g_limited_login_message0, 0, 0));
        if (m_ui40 != nullptr) {
            OggyDataValues values(1);
            values.SetWideString(0, text.c_str());
            auto* interface = m_ui40->interface;
            interface->set_member(m_ui40, m_members1f0[3], nullptr,
                                  values.GetCount(), values.GetData());
        }
    }

    wchar_t start_date[64];
    sub_140617940(&m_info290.start, start_date, 64);
    wchar_t end_date[64];
    sub_140617940(&m_info290.end, end_date, 64);
    wchar_t combined[256];
    sub_1402ab5d0(combined, 256,
                  sub_14066d170(this, g_limited_login_message1, 0, 0),
                  start_date, end_date);
    {
        std::wstring text(combined);
        if (m_ui40 != nullptr) {
            OggyDataValues values(1);
            values.SetWideString(0, text.c_str());
            auto* interface = m_ui40->interface;
            interface->set_member(m_ui40, m_members1f0[4], nullptr,
                                  values.GetCount(), values.GetData());
        }
    }
    sub_140560ea0(this, 0, m_option2f0);
    int final_flag = m_info290.value48;
    if (m_ui40 != nullptr) {
        OggyDataValues values(1);
        values.SetInt(0, final_flag);
        auto* interface = m_ui40->interface;
        interface->set_member(m_ui40, m_members1f0[19], nullptr,
                              values.GetCount(), values.GetData());
    }
}

void LimitedLoginBonusUI::vf09(float elapsed) {
    if (m_ui40 == nullptr) {
        if (!OggyBase::vf07() || !FileReady(m_file300) ||
            !FileReady(m_file310) || !FileReady(m_file320)) return;
        m_visual308 = sub_1405615c0(this, m_file300);
        m_visual318 = sub_1405615c0(this, m_file310);
        m_visual328 = sub_1405615c0(this, m_file320);
        OggyBase::vf08(1, -1, 30);
        sub_14066d890(this, 3, 0, 0);
        const char* const* name = g_limited_login_ui_members;
        std::uintptr_t* member = m_members1f0;
        for (std::size_t remaining = 20; remaining != 0;
             --remaining, ++name, ++member)
            *member = m_ui40->interface->lookup(m_ui40, *name);
        sub_140561af0(this);
        vf03();
    }
    OggyBase::vf09(elapsed);
}
}}}  // namespace XG::Game::Menu
