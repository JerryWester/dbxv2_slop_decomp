#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Menu {

class PresentPoly {
public:
    virtual ~PresentPoly() {}
};

class PresentListener1 {
public:
    virtual ~PresentListener1() {}
};

class PresentListener2 {
public:
    virtual ~PresentListener2() {}
};

struct PresentStr {
    ~PresentStr();  // sub_140049330
    unsigned char m_data[0x20];
};

struct PresentSub20 {
    ~PresentSub20();  // sub_1401b9fe0
    unsigned char m_data[0x20];
};

struct PresentItem148 {
    ~PresentItem148();  // sub_1405911d0
    unsigned char m_data[0x148];
};

struct PresentItemE8 {
    ~PresentItemE8();  // sub_1405911b0
    unsigned char m_data[0xe8];
};

struct PresentSub238 {
    PresentStr m_arr000[69];   // +0x000
    PresentStr m_arr8a0[6];    // +0x8a0
    PresentStr m_arr960[8];    // +0x960
    PresentStr m_arra60[3];    // +0xa60
    PresentStr m_arrac0[12];   // +0xac0
    PresentSub20 m_subc40;     // +0xc40
    PresentSub20 m_subc60;     // +0xc60
    PresentSub20 m_subc80;     // +0xc80
    PresentSub20 m_subca0;     // +0xca0
    PresentSub20 m_subcc0;     // +0xcc0
    PresentSub20 m_subce0;     // +0xce0
};

struct PresentList72F0 {
    void Remove(PresentListener2* listener);  // sub_1406ae4c0
    unsigned char m_data[0x330];
};

struct PresentList7620 {
    void Remove(PresentListener1* listener);  // sub_1406b0080
    unsigned char m_data[0x10];
};

struct PresentMgrD110 {
    unsigned char m_pad00[0x72f0];
    PresentList72F0 m_list72f0;  // +0x72f0
    PresentList7620 m_list7620;  // +0x7620
};

extern PresentMgrD110* g_present_mgr_d110;  // dat_14158d110
void PresentLock();                         // sub_1406a3b90
void PresentUnlock();                       // sub_1406a3f20

class Present
    : public OggyBaseSe,
      public PresentListener1,
      public PresentListener2 {
public:
    ~Present() override;
    void vf03() override;

private:
    void Func66DBD0();  // sub_14066dbd0
    void Func2C7810();  // sub_1402c7810

    unsigned char m_pad200[0x18];   // +0x200
    PresentPoly* m_obj218;          // +0x218
    PresentPoly* m_obj220;          // +0x220
    PresentPoly* m_obj228;          // +0x228
    PresentPoly* m_obj230;          // +0x230
    PresentSub238* m_sub238;        // +0x238
    unsigned char m_pad240[0x1c0];  // +0x240
    PresentSub20 m_sub400;          // +0x400
    PresentSub20 m_sub420;          // +0x420
    PresentSub20 m_sub440;          // +0x440
    PresentSub20 m_sub460;          // +0x460
    PresentItem148 m_arr480[20];    // +0x480
    PresentItem148 m_arr1e20[100];  // +0x1e20
    PresentItemE8 m_arr9e40[50];    // +0x9e40
    unsigned char m_padcb90[0x20];  // +0xcb90
    PresentSub20 m_subcbb0;         // +0xcbb0
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
