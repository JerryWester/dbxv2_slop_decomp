#include "XG/Heap.h"
#include "Game/Menu/MenuPhotoSettingsHud.h"
#include <cstddef>

// The string destructor is shared out of line (sub_140049330), as is the
// buffer allocation (sub_14003de60).
namespace std {
extern template basic_string<wchar_t>::~basic_string();
extern template wchar_t* allocator<wchar_t>::allocate(size_t);
}

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);
void sub_1402b9ad0();
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
int sub_14066d5a0(OggyBase* self);  // flag 1: suspended
void sub_14066d620(OggyBase* self, const char* path, int flags);
void sub_14066d830(OggyBase* self, int mask, int enabled);

extern const char* g_photo_settings_files[2];             // dat_1414c15b0: POPUP_PHOTO.iggy, .iggytex
extern const wchar_t* g_photo_settings_key_templates[4];  // dat_1414c15c0: OPT_STR/CMN/TXT/DLG_00_000
extern const wchar_t* g_photo_settings_heading_key;       // dat_1414c15e0: PHO_STR_00_000
extern const wchar_t* g_photo_settings_title_keys[8];     // dat_1414c15f0
extern const wchar_t* g_photo_settings_option_keys[35];   // dat_1414c1630

// 32-byte movie argument. Type 4 carries a double.
struct PhotoSettingsUiValue {
    int type;
    int unknown04;
    void* unknown08;
    double number;
    void* unknown18;
};
static_assert(sizeof(PhotoSettingsUiValue) == 0x20, "UI value size");

// Retail expands the same call in vf09, vf12 and GetConfig.
__forceinline void InvokeMethod(Common::OggyUiPrefix* ui, const char* method) {
    const Common::OggyUiPrefix::Interface* interface = ui->interface;
    interface->set_member(ui, interface->lookup(ui, method), nullptr, 0, nullptr);
}

MenuPhotoSettingsHud::MenuPhotoSettingsHud()
    : OggyBaseSe(2, 256), m_state210(0), m_unk214(0), m_row238(-1) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_photo_settings_files[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/photo_text", 1);
    OggyBase::vf05();
}

inline MenuPhotoSettingsHud::~MenuPhotoSettingsHud() {
    Battle::ReleaseCharacterFiles(&m_char_files);
    sub_14066d830(this, 1, 1);
}

void MenuPhotoSettingsHud::vf15(const OggyEventPrefix*) {
    m_state210 = 2;
}

void MenuPhotoSettingsHud::vf13(const OggyEventPrefix*) {
    m_state210 = 3;
    sub_14066d830(this, 1, 1);
}

void MenuPhotoSettingsHud::vf14(const OggyEventPrefix*) {
    m_state210 = 3;
    sub_14066d830(this, 1, 1);
}

void MenuPhotoSettingsHud::vf17(const OggyEventPrefix* event) {
    const EventNumbersPrefix* numbers = reinterpret_cast<const EventNumbersPrefix*>(event);
    const int row = static_cast<int>(numbers->first.first_number);
    if (row >= 0 && row < MenuPhotoSettingsConfig::kCount) {
        m_config1f0.values[row] = static_cast<short>(numbers->second_number);
        m_row238 = 0;
    }
}

void MenuPhotoSettingsHud::vf12() {
    Common::OggyUiPrefix* ui = m_ui40;
    InvokeMethod(ui, "Exit");
    InvokeMethod(ui, "RequestData");
}

void MenuPhotoSettingsHud::GetConfig(MenuPhotoSettingsConfig* config) {
    InvokeMethod(m_ui40, "GetConfigData");
    *config = m_config1f0;
}

const wchar_t* MenuPhotoSettingsHud::GetHelpText(int* row) {
    *row = m_row238;
    const wchar_t* key = MakeTextKey(2, 0, m_row238);
    return sub_14066d170(this, key, 1, 0);
}

void MenuPhotoSettingsHud::ClearState() {
    m_state210 = 0;
}

void MenuPhotoSettingsHud::SetConfig(const MenuPhotoSettingsConfig* config) {
    if (m_ui40 == nullptr) {
        return;
    }
    PhotoSettingsUiValue result;
    PhotoSettingsUiValue values[8];
    values[0].type = 4;
    values[0].number = config->values[0];
    values[1].type = 4;
    values[1].number = config->values[1];
    values[2].type = 4;
    values[2].number = config->values[2];
    values[3].type = 4;
    values[3].number = config->values[3];
    values[4].type = 4;
    values[4].number = config->values[4];
    values[5].type = 4;
    values[5].number = config->values[5];
    values[6].type = 4;
    values[6].number = config->values[6];
    values[7].type = 4;
    values[7].number = config->values[7];
    // Retail looks the method up twice and ignores the first result.
    m_ui40->interface->lookup(m_ui40, "SetConfigData");
    Common::OggyUiPrefix* ui = m_ui40;
    const Common::OggyUiPrefix::Interface* interface = ui->interface;
    interface->set_member(ui, interface->lookup(ui, "SetConfigData"), &result, 8, values);
}

void MenuPhotoSettingsHud::vf09(float elapsed) {
    if (sub_14066d5a0(this)) {
        return;
    }
    OggyBase::vf09(elapsed);
    if (m_ui40 != nullptr || !OggyBase::vf07()) {
        return;
    }
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf08(1, 0, 0);
    // The lookups below have no other effect here; their results are unused.
    const wchar_t* key = MakeTextKey(0, 0, 4);
    sub_14066d170(this, key, 1, 0);
    sub_14066d170(this, key, 0, 0);
    key = MakeTextKey(0, 0, 6);
    sub_14066d170(this, key, 1, 0);
    sub_14066d170(this, key, 0, 0);
    sub_1402c8340(this, 3, sub_14066d170(this, g_photo_settings_heading_key, 0, 0));
    for (unsigned int i = 0; i < 8; ++i) {
        sub_1402c8340(this, 4 + i, sub_14066d170(this, g_photo_settings_title_keys[i], 0, 0));
    }
    for (unsigned int i = 0; i < 35; ++i) {
        sub_1402c8340(this, 12 + i, sub_14066d170(this, g_photo_settings_option_keys[i], 0, 0));
    }
    m_row238 = 0;
    m_unk214 = 0;
    sub_1402b9ad0();
    m_state210 = 0;
    m_row238 = 0;
    InvokeMethod(m_ui40, "Start");
}

// Not matching: retail inlines the string assignment, including its reallocation
// through allocator::allocate (sub_14003de60), while v141 /Ob1 calls
// basic_string::assign(const wchar_t*, size_t) out of line.
const wchar_t* MenuPhotoSettingsHud::MakeTextKey(unsigned int kind, int page, int row) {
    wchar_t digits[5];
    m_key218 = g_photo_settings_key_templates[kind];
    sub_1402ab5d0(digits, 5, L"%02d", page);
    m_key218[8] = digits[0];
    m_key218[9] = digits[1];
    sub_1402ab5d0(digits, 5, L"%03d", row);
    m_key218[11] = digits[0];
    m_key218[12] = digits[1];
    m_key218[13] = digits[2];
    return m_key218.c_str();
}
}}}  // namespace XG::Game::Menu
