#include "XG/Heap.h"
#include "Game/Menu/TtlShopPopup.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
extern void* g_1415681d0;  // dat_1415681d0: global menu service
void* sub_140668cb0(void* service);
const wchar_t* sub_140678010(void* table, int item);
const wchar_t* sub_140679040(void* table, int item);
const wchar_t* sub_140618680(void* source, int index);

// Save view behind dat_141568310. sub_1408522c0 checks the save's guarded
// copies and returns a by-value reference whose first member is the data.
struct TtlShopSaveData {
    unsigned char m_pad0000[0x29b0];
    unsigned char m_flags29b0[0x420];  // read when the category is 0
    unsigned char m_flags2dd0[1];      // read otherwise; extent unknown
};
struct TtlShopSaveRef {
    TtlShopSaveData* data;
};
struct TtlShopSave {
    TtlShopSaveRef GetRef();  // sub_1408522c0
};
struct TtlShopSaveSys {
    TtlShopSave* GetSave();  // sub_140828cf0
};
extern TtlShopSaveSys* g_ttl_shop_sys_8310;  // dat_141568310

TtlShopPopup::TtlShopPopup(void* source) : ShopPopup(nullptr), m_source2c0(source) {}

void TtlShopPopup::Show(int first, int second, int third, int fourth) {
    Func5EFB60(0, first, second, third, fourth, 1, 1, -1, -1, -1, -1, -1, -1, -1, -1, -1);
}

// Not matching: retail inlines the whole C-string assign (length scan, in-place
// copy or reallocation via sub_14003de60/sub_140041ac0), while v141 /Ob1 keeps
// basic_string::assign(const wchar_t*, size_t) out of line here.
std::wstring TtlShopPopup::vf18(int index) {
    return std::wstring(sub_140618680(m_source2c0, index));
}

const wchar_t* TtlShopPopup::vf19(int category, int item) {
    void* table = sub_140668cb0(g_1415681d0);
    if (category == 0) {
        return sub_140678010(table, item);
    }
    return sub_140679040(table, item);
}

int TtlShopPopup::vf20(int category, int item, int) {
    TtlShopSave* save = g_ttl_shop_sys_8310->GetSave();
    if (save == nullptr) {
        return 0;
    }
    if (category == 0) {
        return save->GetRef().data->m_flags29b0[item];
    }
    return save->GetRef().data->m_flags2dd0[item];
}
}}}  // namespace XG::Game::Menu
