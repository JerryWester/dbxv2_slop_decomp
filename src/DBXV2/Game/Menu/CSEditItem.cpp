#include "XG/Heap.h"
#include "Game/Menu/CSEditItem.h"
#include "Game/Menu/LoginBonus.h"
#include "Game/Menu/ItemList.h"
#include "Game/Menu/CSDetailWindow.h"
#include "Game/Menu/ButtonGuide.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names and argument meanings; implementations external.
extern const char* const g_cs_edit_item_resources[2];
extern void* g_141568310;
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_14066d620(OggyBase* self, const char* path, int flags);
void sub_14066dbd0(OggyBase* self);
void* sub_140828bb0(void* self);
void sub_14083bb70(void* self, int index);
void sub_140542050(ItemList* self);
void sub_1408564f0(int index, int* first, int* second);

CSEditItem::CSEditItem()
    : OggyBaseSe(2, 12), m_value1f0(0), m_text218(nullptr),
      m_list220(nullptr), m_detail228(nullptr), m_guide230(nullptr),
      m_unknown238(nullptr) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_cs_edit_item_resources[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/menu_shop_text", 1);
    OggyBase::vf05();
    m_text218 = XG_NEW LoginBonusTextState(32, 4, 1.0f, 0);
    sub_14083bb70(sub_140828bb0(g_141568310), 8);
    m_list220 = XG_NEW ItemList(13, 1, ItemListArguments{nullptr, nullptr});
    sub_140542050(m_list220);
    m_detail228 = XG_NEW CSDetailWindow(m_text218, 0);
    m_guide230 = XG_NEW ButtonGuide();
    for (int i = 0; i < 4; ++i) {
        sub_1408564f0(i, &m_pairs1f8[i].first, &m_pairs1f8[i].second);
    }
}

CSEditItem::~CSEditItem() {
    sub_14066dbd0(this);
    if (m_text218 != nullptr) {
        delete m_text218;
        m_text218 = nullptr;
    }
    if (m_list220 != nullptr) {
        delete m_list220;
        m_list220 = nullptr;
    }
    if (m_detail228 != nullptr) {
        delete m_detail228;
        m_detail228 = nullptr;
    }
    if (m_guide230 != nullptr) {
        delete m_guide230;
        m_guide230 = nullptr;
    }
}
}}}  // namespace XG::Game::Menu
