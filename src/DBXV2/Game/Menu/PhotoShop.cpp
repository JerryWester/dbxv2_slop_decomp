#include "XG/Heap.h"
#include "Game/Menu/PhotoShop.h"
#include "Game/Menu/LoginBonus.h"

namespace XG {
namespace Game {
namespace Menu {
// GUESS: helper/global names and argument meanings; implementations external.
extern const char* const g_photo_shop_resources[2];
extern void* g_1415681f0;
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c8420(OggyBase* self, int first, int second);
int sub_140363200(void* manager, int group);
void* sub_140362760(int first, int second);
void sub_140363bf0(void* handle);

PhotoShop::PhotoShop(LoginBonusTextState* text)
    : OggyBaseSe(2, 18), m_value1f0(12), m_text280(text),
      m_handle288(nullptr), m_owns_text290(0), m_value2b8(-1) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_photo_shop_resources[i], 1, 0);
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

PhotoShop::~PhotoShop() {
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
}  // namespace Menu
}  // namespace Game
}  // namespace XG
