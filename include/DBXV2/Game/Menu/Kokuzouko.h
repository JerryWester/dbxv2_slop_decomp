#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Menu/CmnDialog.h"
#include "Game/Menu/FesReceptionState.h"
#include "Game/Menu/OggyBaseSe.h"
#include "XG/Heap.h"
#include <string>
#include <vector>

namespace XG {
namespace Game {
namespace Menu {

class KokuzoukoPoly {
public:
    virtual ~KokuzoukoPoly() {}
};

class KokuzoukoSys {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04(int arg) = 0;  // +0x20
};

struct KokuzoukoStr {
    ~KokuzoukoStr();  // sub_140049330
    unsigned char m_data[0x20];
};

struct KokuzoukoElem90 {
    unsigned short m_id;         // +0x00, read by Kokuzouko slot 17
    unsigned char m_data[0x8e];  // +0x02
};

struct KokuzoukoSub260 {
    KokuzoukoSub260(int columns, int rows, float scale, int flags);  // sub_140615940 (0xd00 bytes)
    KokuzoukoStr m_arr000[69];   // +0x000
    KokuzoukoStr m_arr8a0[6];    // +0x8a0
    KokuzoukoStr m_arr960[8];    // +0x960
    KokuzoukoStr m_arra60[3];    // +0xa60
    KokuzoukoStr m_arrac0[12];   // +0xac0
    KokuzoukoStr m_strc40;       // +0xc40
    KokuzoukoStr m_strc60;       // +0xc60
    KokuzoukoStr m_strc80;       // +0xc80
    KokuzoukoStr m_strca0;       // +0xca0
    KokuzoukoStr m_strcc0;       // +0xcc0
    KokuzoukoStr m_strce0;       // +0xce0
};

KokuzoukoSys* KokuzoukoGetSys();  // sub_1402e3550

// GUESS: name. Service returned by sub_140788630; the constructors call its
// slot 8 when sub_140619700 reports it active.
class KokuzoukoService {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;  // +0x40
};
KokuzoukoService* KokuzoukoGetService();  // sub_140788630

// Zeny popups created by slot 17. Only the constructors are known here.
struct ZenySelectRange {
    ZenySelectRange() {}
    int kind;
    int low;
    int high;
};

class ZenySelect : public OggyBaseSe {
public:
    ZenySelect(int mode, const ZenySelectRange* first, const ZenySelectRange* second);  // 0x14062ddd0
    ~ZenySelect() override;

private:
    unsigned char m_opaque1f0[0x70];  // object size 0x260
};

class CSZenyWindow : public OggyBaseSe {
public:
    CSZenyWindow(int first, int second, int third);  // 0x14062c260
    ~CSZenyWindow() override;

private:
    unsigned char m_opaque1f0[0x60];  // object size 0x250
};

class Kokuzouko : public OggyBaseSe {
public:
    Kokuzouko(int mode, int arg2, int value, int arg4, int arg5);
    ~Kokuzouko() override;
    void vf03() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* ctx) override;
    void vf14(const OggyEventPrefix* event) override;
    void vf15(const OggyEventPrefix* event) override;
    void vf17(const OggyEventPrefix* event) override;

private:
    typedef void (Kokuzouko::*Proc)();

    void Func66DBD0();  // sub_14066dbd0
    void Func2C7810();  // sub_1402c7810
    void Func54C150();  // sub_14054c150
    void Func54C660(int arg);  // sub_14054c660
    void Func54D0C0(int page, int value);  // sub_14054d0c0
    void Func54D100(int arg);  // sub_14054d100
    void Func54D360(int arg);  // sub_14054d360
    void Func54D660(int arg);  // sub_14054d660
    void Func54D9B0(int arg);  // sub_14054d9b0
    void Func54F2B0(int page, int value, int id);  // sub_14054f2b0
    void Func54FBD0(float elapsed);  // sub_14054fbd0
    void Proc54FE10();  // sub_14054fe10

    int m_mode1f0;                          // +0x1f0
    int m_value1f4;                         // +0x1f4
    int m_unk1f8;                           // +0x1f8
    int m_unk1fc;                           // +0x1fc
    int m_unk200;                           // +0x200
    int m_pad204;                           // +0x204
    Proc m_proc208;                         // +0x208 (0x10B)
    std::vector<int> m_vec218;              // +0x218
    std::vector<int> m_vec230;              // +0x230
    std::vector<KokuzoukoElem90> m_vec248;  // +0x248
    KokuzoukoSub260* m_sub260;              // +0x260
    Battle::CharacterFileTable m_char_files;// +0x268
    std::wstring m_str288;                  // +0x288
    std::wstring m_arr2a8[7];               // +0x2a8
    std::wstring m_arr388[7];               // +0x388
    FesReceptionState m_fes468;             // +0x468 (0xa0B)
    int m_values508[4];                     // +0x508, indexed by mode
    int m_unk518;                           // +0x518
    int m_pad51c;                           // +0x51c
    std::wstring m_str520;                  // +0x520
    std::wstring m_str540;                  // +0x540
    KokuzoukoPoly* m_obj560;                // +0x560
    KokuzoukoPoly* m_obj568;                // +0x568
    CmnDialog* m_dialog570;                 // +0x570
    int m_unk578;                           // +0x578
    int m_pad57c;                           // +0x57c
    OggyBase* m_obj580;                     // +0x580
    OggyBase* m_zeny_select588;             // +0x588
    int m_unk590;                           // +0x590
    int m_pad594;                           // +0x594
    OggyBase* m_zeny_window598;             // +0x598
    OggyBase* m_obj5a0;                     // +0x5a0
    void* m_unk5a8;                         // +0x5a8
    void* m_unk5b0;                         // +0x5b0
    int m_unk5b8;                           // +0x5b8
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
