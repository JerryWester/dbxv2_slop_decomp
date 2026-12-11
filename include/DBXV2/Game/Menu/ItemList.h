#pragma once
#include "Game/Menu/CSDetailWindow.h"
#include "Game/Menu/OggyBaseSe.h"
#include <vector>
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Menu {

// GUESS: nominal argument type. Constructor/setter copy this 16-byte record.
// Callers supply a code address plus object context; callback signature unknown.
struct ItemListArguments {
    // Address-only function-pointer erasure; never call through this type.
    void (*callback_address)();
    void* context;
};

class ItemListPoly {
public:
    virtual ~ItemListPoly() {}
};

struct ItemListStr {
    ~ItemListStr();  // sub_140049330
    unsigned char m_data[0x20];
};

struct ItemListSub20 {
    ~ItemListSub20();  // sub_1401b9fe0
    unsigned char m_data[0x20];
};

// 0xb0-byte list record; vf09 reads +0x00/+0x04 and the selected flag +0xa4.
struct ItemListEntry {
    int m_kind00;
    int m_item04;
    unsigned char m_pad08[0x9c];
    int m_selected0a4;
    unsigned char m_pad0a8[0x08];
};
static_assert(sizeof(ItemListEntry) == 0xb0, "vf09 divides list spans by 0xb0");

struct ItemListSub338 {
    ~ItemListSub338();  // 0x1400577f0
    unsigned char m_data[0x18];
};

// GUESS: callback type; vf09 calls it with (multi, kind, item, context).
typedef void (*ItemListCallback)(int multi, int kind, int item, void* context);

struct ItemListSub278 {
    ItemListStr m_arr000[69];   // +0x000
    ItemListStr m_arr8a0[6];    // +0x8a0
    ItemListStr m_arr960[8];    // +0x960
    ItemListStr m_arra60[3];    // +0xa60
    ItemListStr m_arrac0[12];   // +0xac0
    ItemListSub20 m_subc40;     // +0xc40
    ItemListSub20 m_subc60;     // +0xc60
    ItemListSub20 m_subc80;     // +0xc80
    ItemListSub20 m_subca0;     // +0xca0
    ItemListSub20 m_subcc0;     // +0xcc0
    ItemListSub20 m_subce0;     // +0xce0
};

class ItemList : public OggyBaseSe {
public:
    ItemList(int first, int second, const ItemListArguments& arguments);
    ~ItemList() override;
    void vf09(float elapsed) override;
    void vf13(const OggyEventPrefix* event) override;

private:
    int Func66D5E0(int arg);             // sub_14066d5e0
    void Func66DBD0();                   // sub_14066dbd0
    void Func2C8420(int arg1, int arg2); // sub_1402c8420
    void Func546540();                   // sub_140546540
    void Func541E60();                   // sub_140541e60
    void Func543070();                   // sub_140543070
    void Func542D90(int arg);            // sub_140542d90
    void Func5484C0(float elapsed);      // sub_1405484c0
    void Func5487B0(float elapsed);      // sub_1405487b0

    int m_mode1f0;                  // +0x1f0
    int m_dirty1f4;                 // +0x1f4
    std::vector<ItemListEntry> m_vec1f8;  // +0x1f8
    std::vector<ItemListEntry> m_vec210;  // +0x210
    unsigned char m_pad228[0x08];   // +0x228
    int m_page230;                  // +0x230
    int m_index234;                 // +0x234
    unsigned char m_pad238[0x08];   // +0x238
    int m_pending240;               // +0x240
    unsigned char m_pad244[0x28];   // +0x244
    int m_state26c;                 // +0x26c
    unsigned char m_pad270[0x04];   // +0x270
    int m_loaded274;                // +0x274
    ItemListSub278* m_sub278;       // +0x278
    ItemListSub20 m_sub280;         // +0x280
    ItemListCallback m_callback2a0; // +0x2a0
    void* m_context2a8;             // +0x2a8
    unsigned char m_pad2b0[0x40];   // +0x2b0
    int m_flag2f0;                  // +0x2f0
    int m_notify2f4;                // +0x2f4
    int m_multi2f8;                 // +0x2f8
    unsigned char m_pad2fc[0x04];   // +0x2fc
    OggyBase* m_obj300;             // +0x300
    OggyBase* m_obj308;             // +0x308
    OggyBase* m_obj310;             // +0x310
    CSDetailWindow* m_obj318;       // +0x318
    CSDetailWindow* m_obj320;       // +0x320
    OggyBase* m_obj328;             // +0x328
    OggyBase* m_obj330;             // +0x330
    ItemListSub338 m_sub338;        // +0x338
    unsigned char m_pad350[0x04];   // +0x350
    int m_value354;                 // +0x354
    int m_value358;                 // +0x358
    int m_value35c;                 // +0x35c
    unsigned char m_pad360[0x08];   // +0x360
    ItemListStr m_arr368[11];       // +0x368
    ItemListSub20 m_sub4c8;         // +0x4c8
    ItemListSub20 m_sub4e8;         // +0x4e8
    ItemListSub20 m_sub508;         // +0x508
    int m_kind528;                  // +0x528
    int m_value52c;                 // +0x52c
    unsigned char m_pad530[0x08];   // +0x530
    std::uintptr_t m_member538;     // +0x538 "requestListEnd"
    int m_value540;                 // +0x540
    int m_refresh544;               // +0x544
    unsigned char m_pad548[0x08];   // +0x548
};
static_assert(sizeof(ItemList) == 0x550, "observed ItemList allocation");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
