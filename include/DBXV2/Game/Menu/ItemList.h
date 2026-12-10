#pragma once
#include "Game/Menu/OggyBaseSe.h"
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

struct ItemListSub18 {
    ~ItemListSub18();  // sub_140203f80
    unsigned char m_data[0x18];
};

struct ItemListSub338 {
    ~ItemListSub338();  // 0x1400577f0
    unsigned char m_data[0x30];
};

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

private:
    int Func66D5E0(int arg);             // sub_14066d5e0
    void Func66DBD0();                   // sub_14066dbd0
    void Func2C8420(int arg1, int arg2); // sub_1402c8420

    unsigned char m_pad1f0[0x08];   // +0x1f0
    ItemListSub18 m_sub1f8;         // +0x1f8
    ItemListSub18 m_sub210;         // +0x210
    unsigned char m_pad228[0x50];   // +0x228
    ItemListSub278* m_sub278;       // +0x278
    ItemListSub20 m_sub280;         // +0x280
    unsigned char m_pad2a0[0x60];   // +0x2a0
    ItemListPoly* m_obj300;         // +0x300
    ItemListPoly* m_obj308;         // +0x308
    ItemListPoly* m_obj310;         // +0x310
    ItemListPoly* m_obj318;         // +0x318
    ItemListPoly* m_obj320;         // +0x320
    ItemListPoly* m_obj328;         // +0x328
    ItemListPoly* m_obj330;         // +0x330
    ItemListSub338 m_sub338;        // +0x338
    ItemListStr m_arr368[11];       // +0x368
    ItemListSub20 m_sub4c8;         // +0x4c8
    ItemListSub20 m_sub4e8;         // +0x4e8
    ItemListSub20 m_sub508;         // +0x508
    unsigned char m_pad528[0x28];   // +0x528
};
static_assert(sizeof(ItemList) == 0x550, "observed ItemList allocation");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
