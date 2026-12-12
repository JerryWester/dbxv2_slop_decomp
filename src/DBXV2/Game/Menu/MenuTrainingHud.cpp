#include "XG/Heap.h"
#include "Game/Menu/MenuTrainingHud.h"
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
void* sub_1402edf70(int index);
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
int sub_14066d5a0(OggyBase* self);  // flag 1: suspended
void sub_14066d620(OggyBase* self, const char* path, int flags);
void sub_14066d830(OggyBase* self, int mask, int enabled);

extern const char* g_popup_training_files[2];         // dat_1414c0b10: POPUP_TRAINING.iggy, .iggytex
extern const wchar_t* g_training_key_templates[4];    // dat_1414c0b20: OPT_STR/CMN/TXT/DLG_00_000
extern const char* g_training_message_path;           // dat_1414c0b40: data/msg/option_text
extern const char* g_training_button_key;             // dat_1414c0b48: BHD_BTN_00_010
extern const char* g_training_title_keys[6];          // dat_1414c0b50: BHD_TRA_000_00..05
extern const char* g_training_option_keys[27];        // dat_1414c0b80: BHD_TRA_001_xx

// 32-byte movie argument. Type 4 carries a double.
struct TrainingUiValue {
    int type;
    int unknown04;
    void* unknown08;
    double number;
    void* unknown18;
};
static_assert(sizeof(TrainingUiValue) == 0x20, "UI value size");

// The narrow-name lookup returns the table's raw text, which is UTF-16 here.
__forceinline const wchar_t* ResolveText(const Common::Message::MsgData* messages, const char* name,
                                         unsigned int sub_index) {
    return reinterpret_cast<const wchar_t*>(
        Common::Message::MsgData::ResolveTextA(messages, name, sub_index));
}

// Retail expands the same call in vf09, vf12 and GetConfig.
__forceinline void InvokeMethod(Common::OggyUiPrefix* ui, const char* method) {
    const Common::OggyUiPrefix::Interface* interface = ui->interface;
    interface->set_member(ui, interface->lookup(ui, method), nullptr, 0, nullptr);
}

MenuTrainingHud::MenuTrainingHud(const Common::Message::MsgData* messages)
    : OggyBaseSe(2, 64), m_messages1f0(messages), m_state214(0), m_unk218(0), m_row240(-1) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_popup_training_files[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, g_training_message_path, 1);
    OggyBase::vf05();
}

inline MenuTrainingHud::~MenuTrainingHud() {
    sub_14066d830(this, 1, 1);
}

void MenuTrainingHud::vf15(const OggyEventPrefix*) {
    m_state214 = 2;
}

void MenuTrainingHud::vf13(const OggyEventPrefix*) {
    m_state214 = 3;
    sub_14066d830(this, 1, 1);
}

void MenuTrainingHud::vf14(const OggyEventPrefix*) {
    m_state214 = 3;
    sub_14066d830(this, 1, 1);
}

void MenuTrainingHud::vf17(const OggyEventPrefix* event) {
    const EventNumbersPrefix* numbers = reinterpret_cast<const EventNumbersPrefix*>(event);
    const int row = static_cast<int>(numbers->first.first_number);
    if (row >= 0 && row < MenuTrainingConfig::kCount) {
        m_config1f8.values[row] = static_cast<short>(numbers->second_number);
        m_row240 = 0;
    }
}

void MenuTrainingHud::vf12() {
    Common::OggyUiPrefix* ui = m_ui40;
    InvokeMethod(ui, "Exit");
    InvokeMethod(ui, "RequestData");
}

void MenuTrainingHud::GetConfig(MenuTrainingConfig* config) {
    InvokeMethod(m_ui40, "GetConfigData");
    *config = m_config1f8;
}

const wchar_t* MenuTrainingHud::GetHelpText(int* row) {
    *row = m_row240;
    const wchar_t* key = MakeTextKey(2, 0, m_row240);
    return sub_14066d170(this, key, 0, 0);
}

void MenuTrainingHud::ClearState() {
    m_state214 = 0;
}

void MenuTrainingHud::SetConfig(const MenuTrainingConfig* config) {
    if (m_ui40 == nullptr) {
        return;
    }
    TrainingUiValue result;
    TrainingUiValue values[6];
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
    // Retail looks the method up twice and ignores the first result.
    m_ui40->interface->lookup(m_ui40, "SetConfigData");
    Common::OggyUiPrefix* ui = m_ui40;
    const Common::OggyUiPrefix::Interface* interface = ui->interface;
    interface->set_member(ui, interface->lookup(ui, "SetConfigData"), &result, 6, values);
}

void MenuTrainingHud::SetSlot27(unsigned int index) {
    if (index <= 1) {
        if (m_ui40 != nullptr) {
            void* value = sub_1402edf70(index);
            m_ui40->interface->set_slot27(m_ui40, value);
        }
    }
}

void MenuTrainingHud::vf09(float elapsed) {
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
    const wchar_t* key = MakeTextKey(0, 0, 0);
    sub_14066d170(this, key, 0, 0);
    sub_14066d170(this, key, 0, 0);
    key = MakeTextKey(0, 0, 1);
    sub_14066d170(this, key, 0, 0);
    sub_14066d170(this, key, 0, 0);
    sub_1402c8340(this, 3, ResolveText(m_messages1f0, g_training_button_key, 0));
    for (unsigned int i = 0; i < 6; ++i) {
        sub_1402c8340(this, 4 + i, ResolveText(m_messages1f0, g_training_title_keys[i], 0));
    }
    for (unsigned int i = 0; i < 27; ++i) {
        sub_1402c8340(this, 10 + i, ResolveText(m_messages1f0, g_training_option_keys[i], 0));
    }
    m_row240 = 0;
    m_unk218 = 0;
    sub_1402b9ad0();
    m_state214 = 0;
    m_row240 = 0;
    InvokeMethod(m_ui40, "Start");
}

// Not matching: retail inlines the string assignment, including its reallocation
// through allocator::allocate (sub_14003de60), while v141 /Ob1 calls
// basic_string::assign(const wchar_t*, size_t) out of line.
const wchar_t* MenuTrainingHud::MakeTextKey(unsigned int kind, int page, int row) {
    wchar_t digits[5];
    m_key220 = g_training_key_templates[kind];
    sub_1402ab5d0(digits, 5, L"%02d", page);
    m_key220[8] = digits[0];
    m_key220[9] = digits[1];
    sub_1402ab5d0(digits, 5, L"%03d", row);
    m_key220[11] = digits[0];
    m_key220[12] = digits[1];
    m_key220[13] = digits[2];
    return m_key220.c_str();
}
}}}  // namespace XG::Game::Menu
