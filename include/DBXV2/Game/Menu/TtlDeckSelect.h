#pragma once
#include "Game/Menu/FesReceptionState.h"
#include "Game/Menu/Kokuzouko.h"
#include "Game/Menu/OggyBaseSe.h"
#include "XG/Heap.h"
#include <vector>

namespace XG {
namespace Game {
namespace Menu {

class TtlDeckPoly {
public:
    virtual ~TtlDeckPoly() {}
};

struct TtlDeckElem0A {
    unsigned short m_data[5];
};

struct TtlDeckSub2B0 {
    void Finalize();  // sub_140928150
    std::vector<int> m_vec00;           // +0x00
    std::vector<TtlDeckElem0A> m_vec18; // +0x18
};

struct TtlDeckSave {
    const unsigned short* GetDeck(unsigned char index);  // sub_140852000
};

struct TtlDeckSys8310 {
    TtlDeckSave* GetDeckSave();  // sub_140828cf0
};

struct TtlDeckObj630 {
    void Func8D4820(int arg);  // sub_1408d4820
    void Func8D4810(int arg);  // sub_1408d4810
};

struct TtlDeckObj {
    void Func8A6F90();  // sub_1408a6f90
};

struct TtlDeckSys81D0 {
    TtlDeckObj* Func668CD0();  // sub_140668cd0
    unsigned char m_pad00[0x630];
    TtlDeckObj630* m_obj630;   // +0x630
};

extern TtlDeckSys8310* g_ttl_deck_sys_8310;  // dat_141568310
extern TtlDeckSys81D0* g_ttl_deck_sys_81d0;  // dat_1415681d0
void TtlDeckFunc8CDA30(int arg);             // sub_1408cda30

class TtlDeckSelect : public OggyBaseSe {
public:
    ~TtlDeckSelect() override;

private:
    int Func66D5A0();   // sub_14066d5a0
    int Func66D580();   // sub_14066d580
    void Func2C7810();  // sub_1402c7810

    unsigned char m_pad1f0[0x30];           // +0x1f0
    FesReceptionState* m_fes220;            // +0x220
    TtlDeckPoly* m_obj228;                  // +0x228
    int m_unk230;                           // +0x230
    unsigned char m_pad234[0x04];           // +0x234
    TtlDeckPoly* m_obj238;                  // +0x238
    TtlDeckPoly* m_obj240;                  // +0x240
    TtlDeckPoly* m_obj248;                  // +0x248
    TtlDeckPoly* m_obj250;                  // +0x250
    unsigned char m_pad258[0x08];           // +0x258
    KokuzoukoSub260* m_sub260;              // +0x260
    TtlDeckPoly* m_obj268;                  // +0x268
    TtlDeckPoly* m_obj270;                  // +0x270
    unsigned char m_pad278[0x10];           // +0x278
    int m_unk288;                           // +0x288
    unsigned char m_pad28c[0x24];           // +0x28c
    TtlDeckSub2B0* m_sub2b0;                // +0x2b0
    unsigned short m_deck_snapshot[32][5];  // +0x2b8
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
