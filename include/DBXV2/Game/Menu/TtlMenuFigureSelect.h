#pragma once
#include "Game/Menu/FesReceptionState.h"
#include "Game/Menu/Kokuzouko.h"
#include "Game/Menu/OggyBaseSe.h"
#include "XG/Heap.h"
#include <vector>

namespace XG {
namespace Game {
namespace Menu {

class TtlFigPoly {
public:
    virtual ~TtlFigPoly() {}
};

struct TtlFigElem10 {
    unsigned char m_data[0x10];
};

struct TtlFigSub330 {
    std::vector<TtlFigElem10> m_vec00;  // +0x00
    std::vector<void*> m_vec18;         // +0x18
};

struct TtlFigSub2A0 {
    ~TtlFigSub2A0();  // sub_1400602e0
    unsigned char m_data[0x20];
};

struct TtlFigObj {
    void Func6970E0();  // sub_1406970e0
};

struct TtlFigSys81D0 {
    TtlFigObj* Func668CC0();  // sub_140668cc0
};

extern TtlFigSys81D0* g_ttl_fig_sys_81d0;  // dat_1415681d0
void TtlFigReleaseFes(FesReceptionState* fes);  // sub_14068cee0

class TtlMenuFigureSelect : public OggyBaseSe {
public:
    ~TtlMenuFigureSelect() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* context) override;
    void vf13(const OggyEventPrefix*) override {
        SetMenuFlagMask(2, 1);
        SetMenuFlagMask(1, 1);
    }
    void vf14(const OggyEventPrefix* event) override;

private:
    typedef int (TtlMenuFigureSelect::*StateProc)(float elapsed);
    void Func8BA360();  // sub_1408ba360

    int m_unk1f0;                   // +0x1f0
    int m_unk1f4;                   // +0x1f4
    int m_state1f8;                 // +0x1f8 index into m_procs350
    int m_figure1fc;                // +0x1fc set by vf14
    unsigned char m_pad200[0x10];   // +0x200
    OggyBase* m_obj210;           // +0x210
    int m_flag218;                  // +0x218
    unsigned char m_pad21c[0x04];   // +0x21c
    OggyBase* m_obj220;           // +0x220
    int m_flag228;                  // +0x228
    unsigned char m_pad22c[0x04];   // +0x22c
    OggyBase* m_obj230;           // +0x230
    int m_flag238;                  // +0x238
    unsigned char m_pad23c[0x04];   // +0x23c
    OggyBase* m_obj240;           // +0x240
    OggyBase* m_obj248;           // +0x248
    OggyBase* m_obj250;           // +0x250
    OggyBase* m_obj258;           // +0x258
    OggyBase* m_obj260;           // +0x260
    OggyBase* m_obj268;           // +0x268
    OggyBase* m_obj270;           // +0x270
    OggyBase* m_obj278;           // +0x278
    OggyBase* m_obj280;           // +0x280
    OggyBase* m_obj288;           // +0x288
    unsigned char m_pad290[0x08];   // +0x290
    OggyBase* m_obj298;             // +0x298
    TtlFigSub2A0 m_sub2a0;          // +0x2a0
    OggyBase* m_obj2c0;           // +0x2c0
    FesReceptionState* m_fes2c8;    // +0x2c8
    unsigned char m_pad2d0[0x08];   // +0x2d0
    int m_unk2d8;                   // +0x2d8
    unsigned char m_pad2dc[0x04];   // +0x2dc
    KokuzoukoSub260* m_sub2e0;      // +0x2e0
    KokuzoukoStr m_str2e8;          // +0x2e8
    KokuzoukoStr m_str308;          // +0x308
    unsigned char m_pad328[0x08];   // +0x328
    TtlFigSub330* m_sub330;         // +0x330
    unsigned char m_pad338[0x0c];   // +0x338
    int m_unk344;                   // +0x344 cleared by vf14
    unsigned char m_pad348[0x04];   // +0x348
    int m_value34c;                 // +0x34c read from the UI by vf09
    StateProc m_procs350[4];        // +0x350 GUESS: count (state 3 seen)
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
