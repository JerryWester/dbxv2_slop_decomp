#include "XG/Heap.h"
#include "Game/Menu/CSEditItem.h"
#include "Game/Menu/LoginBonus.h"
#include "Game/Menu/ItemList.h"
#include "Game/Menu/CSDetailWindow.h"
#include "Game/Menu/ButtonGuide.h"
#include <string>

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
void sub_14066d830(OggyBase* self, int first, int second);
int sub_14066d5a0(OggyBase* self);
void sub_14066d890(OggyBase* self, int first, int second, int third);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_1404f5780(CSDetailWindow* detail, int mode, int first, int second);
void sub_1404f5720(CSDetailWindow* detail, int mode, int first, int second, int third);
void sub_140656490(ButtonGuide* guide, int index, int first, int second);
// Object returned by sub_1402d6fc0; only slot 13 is used here.
class CSEditItemNotifier {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();  // equipment changed
};
CSEditItemNotifier* sub_1402d6fc0();
extern void* dat_1415681d0;
void* sub_140668cb0(void* service);
void* sub_140668cc0(void* service);
void sub_1406971d0(void* sound, int category, int cue);
const wchar_t* sub_140678a00(void* table, int category, int item);
extern const wchar_t* dat_1414bb0a8;  // L"---"
std::wstring sub_1402e4870(int slot, int flags);
// Inventory entry returned by sub_14083b360.
struct CSEditItemEntry {
    int category00;
    int item04;
    int count08;
};
void* sub_14083b400(void* save, int kind);
int sub_140043140(void* inventory);  // entry count; ICF-folded with CAccount::GetUserId
CSEditItemEntry* sub_14083b360(void* inventory, int index);
int sub_1408595a0(CSEditItemEntry* entry, int* item);
void sub_140541810(ItemList* list);
void sub_1405415b0(ItemList* list, int kind, int first, int empty_selected);
void sub_140541010(ItemList* list, int category, CSEditItemEntry* entry, int selected);
void sub_140541790(ItemList* list, int category, int item, int value);
int sub_140503030(CSEditItem* self, const void* item);
struct CSEditItemCallback {
    int (*function)(CSEditItem* self, const void* item);
    CSEditItem* self;
};
void sub_140541e10(ItemList* list, CSEditItemCallback* callback);
void sub_140542120(ItemList* list, int first, int second, int third);
struct CSEditItemLabel {
    int index;
    std::wstring text;
};

CSEditItem::CSEditItem()
    : OggyBaseSe(2, 12), m_mode1f0(0), m_selected1f4(0), m_text218(nullptr),
      m_list220(nullptr), m_detail228(nullptr), m_guide230(nullptr),
      m_member238(0) {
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
void CSEditItem::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    int value = static_cast<int>(reinterpret_cast<const EventNumbersPrefix*>(event)->second_number);
    switch (static_cast<int>(event->first_number)) {
        case 9:
            for (int i = 0; i < 4; ++i) {
                int first;
                int second;
                sub_1408564f0(i, &first, &second);
                if (m_pairs1f8[i].first != first || m_pairs1f8[i].second != second) {
                    sub_1402d6fc0()->vf13();
                    break;
                }
            }
            m_mode1f0 = 6;
            sub_14066d830(this, 1, 1);
            break;
        case 10:
            m_selected1f4 = value;
            m_mode1f0 = 2;
            break;
        case 11: {
            m_selected1f4 = value;
            int first;
            int second;
            sub_1408564f0(value, &first, &second);
            if (second == -1) {
                sub_1404f5780(m_detail228, 5, 0, 0);
            } else {
                sub_1404f5720(m_detail228, 1, first, second, 0);
            }
            break;
        }
    }
}

void CSEditItem::vf11(Eva::EmDrawContext* context) {
    OggyBase::vf11(context);
    if (m_list220 != nullptr) m_list220->vf11(context);
    if (m_detail228 != nullptr) m_detail228->vf11(context);
    if (m_guide230 != nullptr) m_guide230->vf11(context);
}

void CSEditItem::vf09(float elapsed) {
    if (sub_14066d5a0(this)) return;
    switch (m_mode1f0) {
        case 0: {
            if (!OggyBase::vf07()) return;
            if (!m_guide230->vf07()) return;
            if (!m_list220->vf07()) return;
            if (!m_detail228->vf07()) return;
            OggyBase::vf08(1, -1, -1);
            sub_14066d890(this, 3, 0, 0);
            sub_1406971d0(sub_140668cc0(dat_1415681d0), 12, 12);
            sub_140656490(m_guide230, 0xd, 0, 0);
            if (m_member238 == 0) m_member238 = m_ui40->interface->lookup(m_ui40, "UpdateIcons");
            static CSEditItemLabel s_labels[4] = {
                {0, L" " + sub_1402e4870(6, 1)},
                {1, L" " + sub_1402e4870(5, 1)},
                {2, L" " + sub_1402e4870(4, 1)},
                {3, L" " + sub_1402e4870(3, 1)},
            };
            for (int i = 0; i < 4; ++i) {
                int index = s_labels[i].index + 1;
                sub_1402c8340(this, index, s_labels[i].text.c_str());
            }
            for (int i = 0; i < 4; ++i) {
                int first;
                int second;
                sub_1408564f0(i, &first, &second);
                const wchar_t* text;
                if (second == -1) {
                    text = dat_1414bb0a8;
                } else {
                    text = sub_140678a00(sub_140668cb0(dat_1415681d0), first, second);
                }
                sub_1402c8340(this, i + 5, text);
            }
            sub_1402c82a0(this, 0, m_selected1f4);
            m_mode1f0 = 1;
            break;
        }
        case 1: {
            static CSEditItemLabel s_labels[4] = {
                {0, L" " + sub_1402e4870(6, 1)},
                {1, L" " + sub_1402e4870(5, 1)},
                {2, L" " + sub_1402e4870(4, 1)},
                {3, L" " + sub_1402e4870(3, 1)},
            };
            s_labels[0].text = L" " + sub_1402e4870(6, 1);
            s_labels[1].text = L" " + sub_1402e4870(5, 1);
            s_labels[2].text = L" " + sub_1402e4870(4, 1);
            s_labels[3].text = L" " + sub_1402e4870(3, 1);
            for (int i = 0; i < 4; ++i) {
                int index = s_labels[i].index + 1;
                sub_1402c8340(this, index, s_labels[i].text.c_str());
            }
            m_ui40->interface->set_member(m_ui40, m_member238, nullptr, 0, nullptr);
            break;
        }
        case 2: {
            sub_140541810(m_list220);
            void* save = sub_140828bb0(g_141568310);
            int first;
            int second;
            sub_1408564f0(m_selected1f4, &first, &second);
            sub_1405415b0(m_list220, 8, -1, second == -1);
            void* inventory = sub_14083b400(save, 8);
            for (int i = 0; i < sub_140043140(inventory); ++i) {
                CSEditItemEntry* entry = sub_14083b360(inventory, i);
                if (entry == nullptr) continue;
                int equipped = sub_1408595a0(entry, &entry->item04);
                if (entry->count08 <= 0 && !equipped) continue;
                sub_140541010(m_list220, entry->category00, entry, second == entry->item04);
                if (equipped) sub_140541790(m_list220, entry->category00, entry->item04, 0);
            }
            CSEditItemCallback callback = {sub_140503030, this};
            sub_140541e10(m_list220, &callback);
            sub_140542120(m_list220, 1, 13, 0);
            sub_140656490(m_guide230, 0x31, 0, 0);
            m_mode1f0 = 3;
            break;
        }
        case 3:
            m_mode1f0 = 1;
            break;
    }
    OggyBase::vf09(elapsed);
    if (m_list220 != nullptr) m_list220->vf09(elapsed);
    if (m_detail228 != nullptr) m_detail228->vf09(elapsed);
    if (m_guide230 != nullptr) m_guide230->vf09(elapsed);
}
}}}  // namespace XG::Game::Menu
