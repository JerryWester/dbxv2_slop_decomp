#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Menu {

class OdekakePoly {
public:
    virtual ~OdekakePoly() {}
};

struct OdekakeStr {
    ~OdekakeStr();  // sub_140049330
    unsigned char m_data[0x20];
};

struct OdekakeSub18 {
    ~OdekakeSub18();  // sub_140070770
    unsigned char m_data[0x18];
};

struct OdekakeSub70 {
    ~OdekakeSub70();  // sub_1405809e0
    unsigned char m_data[0x70];
};

struct OdekakeSub870 {
    OdekakeStr m_arr000[69];   // +0x000
    OdekakeStr m_arr8a0[6];    // +0x8a0
    OdekakeStr m_arr960[8];    // +0x960
    OdekakeStr m_arra60[3];    // +0xa60
    OdekakeStr m_arrac0[12];   // +0xac0
    OdekakeStr m_strc40;       // +0xc40
    OdekakeStr m_strc60;       // +0xc60
    OdekakeStr m_strc80;       // +0xc80
    OdekakeStr m_strca0;       // +0xca0
    OdekakeStr m_strcc0;       // +0xcc0
    OdekakeStr m_strce0;       // +0xce0
};

class OdekakeResult : public OggyBaseSe {
public:
    ~OdekakeResult() override;
    void vf03() override;

private:
    unsigned char m_pad1f0[0x10];   // +0x1f0
    OdekakePoly* m_obj200;          // +0x200
    unsigned char m_pad208[0x18];   // +0x208
    OdekakeSub18 m_sub220;          // +0x220
    OdekakeSub18 m_sub238;          // +0x238
    OdekakeSub18 m_sub250;          // +0x250
    OdekakeStr m_str268;            // +0x268
    OdekakeStr m_str288;            // +0x288
    OdekakeStr m_str2a8;            // +0x2a8
    OdekakeStr m_str2c8;            // +0x2c8
    OdekakeStr m_str2e8;            // +0x2e8
    OdekakeStr m_str308;            // +0x308
    OdekakeStr m_str328;            // +0x328
    OdekakeStr m_str348;            // +0x348
    OdekakeStr m_str368;            // +0x368
    OdekakeStr m_str388;            // +0x388
    unsigned char m_pad3a8[0x08];   // +0x3a8
    OdekakeStr m_str3b0;            // +0x3b0
    OdekakeStr m_str3d0;            // +0x3d0
    OdekakeStr m_str3f0;            // +0x3f0
    OdekakeStr m_str410;            // +0x410
    OdekakeStr m_str430;            // +0x430
    OdekakeStr m_str450;            // +0x450
    OdekakeStr m_str470;            // +0x470
    OdekakeStr m_str490;            // +0x490
    OdekakeStr m_str4b0;            // +0x4b0
    OdekakeSub70 m_arr4d0[8];       // +0x4d0
    unsigned char m_pad850[0x20];   // +0x850
    OdekakeSub870* m_sub870;        // +0x870
    OdekakePoly* m_obj878;          // +0x878
    OdekakePoly* m_obj880;          // +0x880
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
