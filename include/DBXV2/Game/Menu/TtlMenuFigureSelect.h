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

private:
    int m_unk1f0;                   // +0x1f0
    int m_unk1f4;                   // +0x1f4
    unsigned char m_pad1f8[0x18];   // +0x1f8
    TtlFigPoly* m_obj210;           // +0x210
    int m_flag218;                  // +0x218
    unsigned char m_pad21c[0x04];   // +0x21c
    TtlFigPoly* m_obj220;           // +0x220
    int m_flag228;                  // +0x228
    unsigned char m_pad22c[0x04];   // +0x22c
    TtlFigPoly* m_obj230;           // +0x230
    int m_flag238;                  // +0x238
    unsigned char m_pad23c[0x04];   // +0x23c
    TtlFigPoly* m_obj240;           // +0x240
    TtlFigPoly* m_obj248;           // +0x248
    TtlFigPoly* m_obj250;           // +0x250
    TtlFigPoly* m_obj258;           // +0x258
    TtlFigPoly* m_obj260;           // +0x260
    TtlFigPoly* m_obj268;           // +0x268
    TtlFigPoly* m_obj270;           // +0x270
    TtlFigPoly* m_obj278;           // +0x278
    TtlFigPoly* m_obj280;           // +0x280
    TtlFigPoly* m_obj288;           // +0x288
    unsigned char m_pad290[0x10];   // +0x290
    TtlFigSub2A0 m_sub2a0;          // +0x2a0
    TtlFigPoly* m_obj2c0;           // +0x2c0
    FesReceptionState* m_fes2c8;    // +0x2c8
    unsigned char m_pad2d0[0x08];   // +0x2d0
    int m_unk2d8;                   // +0x2d8
    unsigned char m_pad2dc[0x04];   // +0x2dc
    KokuzoukoSub260* m_sub2e0;      // +0x2e0
    KokuzoukoStr m_str2e8;          // +0x2e8
    KokuzoukoStr m_str308;          // +0x308
    unsigned char m_pad328[0x08];   // +0x328
    TtlFigSub330* m_sub330;         // +0x330
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
