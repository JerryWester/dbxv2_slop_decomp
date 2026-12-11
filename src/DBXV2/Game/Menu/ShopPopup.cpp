#include "XG/Heap.h"
#include "Game/Menu/ShopPopup.h"
#include "Game/Menu/LoginBonus.h"

namespace XG {
namespace Game {
namespace Menu {
// GUESS: helper/global names and argument meanings; implementations external.
extern const char* const g_shop_popup_resources[2];
extern void* g_1415681f0;
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c8420(OggyBase* self, int first, int second);
int sub_140363200(void* manager, int group);
void* sub_140362760(int first, int second);
void sub_140363bf0(void* handle);
// GUESS: names. Global menu service (dat_1415681d0) and its item-text table;
// the text lookups return borrowed wide strings.
extern void* g_1415681d0;
void* sub_140668cb0(void* service);
const wchar_t* sub_140678ea0(void* table, int index, int item);
const wchar_t* sub_140678a00(void* table, int category, int item);
int sub_140856d00(int category, int item, int argument);

ShopPopup::ShopPopup(LoginBonusTextState* text)
    : OggyBaseSe(2, 18), m_value1f0(13), m_text280(text),
      m_handle288(nullptr), m_owns_text290(0), m_value2b8(-1) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_shop_popup_resources[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf05();
    if (m_text280 == nullptr) {
        m_text280 = XG_NEW LoginBonusTextState(32, 4, 1.0f, 0);
        m_owns_text290 = 1;
    }
    if (sub_140363200(g_1415681f0, 32)) {
        m_handle288 = sub_140362760(32, 0);
    }
}

ShopPopup::~ShopPopup() {
    sub_1402c8420(this, 0, 4);
    if (m_owns_text290 && m_text280 != nullptr) {
        delete m_text280;
        m_text280 = nullptr;
    }
    if (m_handle288 != nullptr) {
        sub_140363bf0(m_handle288);
        m_handle288 = nullptr;
    }
}

const wchar_t* ShopPopup::vf19(int category, int item) {
    if (category == 9) {
        if (static_cast<unsigned int>(m_value1f0 - 6) <= 1) {
            return m_string298.c_str();
        }
    } else {
        int index = category - 10;
        if (static_cast<unsigned int>(index) <= 5) {
            return sub_140678ea0(sub_140668cb0(g_1415681d0), index, item);
        }
    }
    return sub_140678a00(sub_140668cb0(g_1415681d0), category, item);
}

int ShopPopup::vf20(int category, int item, int argument) {
    if (static_cast<unsigned int>(category - 10) <= 5 || m_value1f0 == 11) {
        return 1;
    }
    if (m_value2b8 != -1) {
        int count = sub_140856d00(category, item, argument);
        return count < m_value2b8 ? count : m_value2b8;
    }
    if (static_cast<unsigned int>(category - 16) <= 1) {
        return 1;
    }
    return sub_140856d00(category, item, argument);
}
}  // namespace Menu
}  // namespace Game
}  // namespace XG
