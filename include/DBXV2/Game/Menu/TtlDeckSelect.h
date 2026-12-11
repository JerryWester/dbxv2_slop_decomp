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
    TtlDeckSub2B0();  // sub_14091f6f0 (zeroes all 0x38 bytes)
    void Load();      // sub_140921ff0
    void Finalize();  // sub_140928150
    std::vector<int> m_vec00;           // +0x00
    std::vector<TtlDeckElem0A> m_vec18; // +0x18
    int m_unk30;                        // +0x30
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

// RTTI: OggyBaseSe-derived child views created by the constructor.
class TtlMenuDetailWindow : public OggyBaseSe {
public:
    struct Request {
        int m_id00;
        int m_id04;
        int m_id08;
        int m_id0c;
        int m_id10;
        int m_unk14;
        int m_unk18;
        bool m_unk1c;
        bool m_unk1d;
        bool m_unk1e;
        bool m_unk1f;
    };
    explicit TtlMenuDetailWindow(int mode);  // 0x1408ab750 (0x2f0 bytes)
    void Open(const Request* request, int arg1, int arg2);  // sub_1408abac0
private:
    unsigned char m_unknown1f0[0x2f0 - 0x1f0];
};

class TtlMenuFigureInfo : public OggyBaseSe {
public:
    explicit TtlMenuFigureInfo(OggyBase* guide);  // 0x1408b20c0 (0x280 bytes)
private:
    unsigned char m_unknown1f0[0x280 - 0x1f0];
};

extern TtlDeckSys8310* g_ttl_deck_sys_8310;  // dat_141568310
extern TtlDeckSys81D0* g_ttl_deck_sys_81d0;  // dat_1415681d0
void TtlDeckFunc8CDA30(int arg);             // sub_1408cda30

class TtlDeckSelect : public OggyBaseSe {
public:
    TtlDeckSelect(int mode, OggyBase* guide);
    ~TtlDeckSelect() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* ctx) override;

private:
    int Func66D5A0();   // sub_14066d5a0
    int Func66D580();   // sub_14066d580
    void Func2C7810();  // sub_1402c7810
    // GUESS: names (sub_1408a8460 / sub_1408a8740), run by vf09 while
    // +0x2a8 and +0x298 are set.
    int Func8A8460();
    void Func8A8740(int value, int below_ten);

    // The state procedures vf09 runs, indexed by m_state218. The common
    // base's multiple inheritance makes these 16-byte member pointers.
    typedef int (TtlDeckSelect::*StateProc)(float elapsed);

    // State procedures the constructor installs (bodies outside this TU).
    int Proc8A93B0(float elapsed);  // sub_1408a93b0
    int Proc8A8960(float elapsed);  // sub_1408a8960
    int Proc8A9000(float elapsed);  // sub_1408a9000
    int Proc8A89F0(float elapsed);  // sub_1408a89f0
    int Proc8A8BF0(float elapsed);  // sub_1408a8bf0
    int Proc8A8B10(float elapsed);  // sub_1408a8b10
    int Proc8A96E0(float elapsed);  // sub_1408a96e0
    int Proc8A8C60(float elapsed);  // sub_1408a8c60
    int Proc8A87F0(float elapsed);  // sub_1408a87f0
    // Separate method whose body the linker folded into sub_1408a8bf0: the
    // constructor reloads the address instead of reusing [4]'s.
    int Proc8A8BF0Folded(float elapsed);
    int Proc8A9130(float elapsed);  // sub_1408a9130
    int Proc8A91E0(float elapsed);  // sub_1408a91e0
    int Proc8A8BE0(float elapsed);  // 0x1408a8be0
    int ProcIdle(float elapsed);    // 0x14001fa10 (shared "return 1" body)

    std::uintptr_t m_members1f0[5];         // +0x1f0 UI members; [4] is set by vf09
    int m_state218;                         // +0x218 index into m_procs400
    unsigned char m_pad21c[0x04];           // +0x21c
    FesReceptionState* m_fes220;            // +0x220
    OggyBase* m_obj228;                     // +0x228
    int m_unk230;                           // +0x230
    unsigned char m_pad234[0x04];           // +0x234
    OggyBase* m_obj238;                     // +0x238
    OggyBase* m_obj240;                     // +0x240
    OggyBase* m_obj248;                     // +0x248
    OggyBase* m_obj250;                     // +0x250
    bool m_flag258;                         // +0x258
    unsigned char m_pad259[0x07];           // +0x259
    KokuzoukoSub260* m_sub260;              // +0x260
    OggyBase* m_obj268;                     // +0x268
    OggyBase* m_obj270;                     // +0x270
    void* m_unk278;                         // +0x278
    void* m_unk280;                         // +0x280
    int m_unk288;                           // +0x288 constructor mode
    int m_unk28c;                           // +0x28c
    int m_unk290;                           // +0x290
    int m_unk294;                           // +0x294
    int m_unk298;                           // +0x298
    unsigned char m_pad29c[0x04];           // +0x29c
    void* m_unk2a0;                         // +0x2a0
    unsigned int m_unk2a8;                  // +0x2a8
    int m_unk2ac;                           // +0x2ac
    TtlDeckSub2B0* m_sub2b0;                // +0x2b0
    unsigned short m_deck_snapshot[32][5];  // +0x2b8
    int m_value3f8;                         // +0x3f8 filled from the UI by vf09
    unsigned char m_pad3fc[0x04];           // +0x3fc
    StateProc m_procs400[15];               // +0x400 (allocation size 0x4f0)
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
