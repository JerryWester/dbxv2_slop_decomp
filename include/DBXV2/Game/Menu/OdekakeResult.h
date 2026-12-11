#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Menu {

// GUESS: owned UI parts; only the slots OdekakeResult calls are named.
class OdekakePoly {
public:
    virtual ~OdekakePoly() {}
    virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06();
    virtual int IsReady();                      // [7]
    virtual void vf08();
    virtual void Update(float elapsed);         // [9]
    virtual void vf10();
    virtual void Draw(Eva::EmDrawContext* ctx);  // [11]
    void Func56490(int a, int b, int c);        // sub_140656490
    void Func55CCC0(int a, int b);              // sub_14055ccc0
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
    typedef void (OdekakeResult::*StateFunc)();

    ~OdekakeResult() override;
    void vf03() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* ctx) override;
    void vf14(const OggyEventPrefix* event) override;

private:
    // States 0, 5 and 8 are distinct empty members that fold into 0x14001f580.
    void State0() {}
    void State5() {}
    void State8() {}
    void State1();        // 0x1405829b0
    void State2();        // sub_1405824f0
    void State3();        // sub_1405829d0
    void State4();        // 0x140582980
    void State6();        // sub_140582720
    void State7();        // sub_140582490
    void State9();        // sub_1405824c0

    int m_state;                    // +0x1f0
    unsigned char m_pad1f4[0x0c];   // +0x1f4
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
    unsigned char m_pad850[0x08];   // +0x850
    int m_unk858;                   // +0x858
    int m_unk85c;                   // +0x85c
    int m_unk860;                   // +0x860
    int m_unk864;                   // +0x864
    int m_page;                     // +0x868
    int m_unk86c;                   // +0x86c
    OdekakeSub870* m_sub870;        // +0x870
    OdekakePoly* m_obj878;          // +0x878
    OdekakePoly* m_obj880;          // +0x880
    int m_unk888;                   // +0x888
    int m_unk88c;                   // +0x88c
    float m_unk890;                 // +0x890
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
