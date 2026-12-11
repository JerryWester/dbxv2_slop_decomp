#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Menu/FesReceptionState.h"
#include "Game/Menu/OggyBaseSe.h"
#include "XG/Heap.h"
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
    unsigned char m_data[0x90];
};

struct KokuzoukoSub260 {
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

class Kokuzouko : public OggyBaseSe {
public:
    ~Kokuzouko() override;
    void vf03() override;

private:
    void Func66DBD0();  // sub_14066dbd0
    void Func2C7810();  // sub_1402c7810

    unsigned char m_pad1f0[0x28];           // +0x1f0
    std::vector<int> m_vec218;              // +0x218
    std::vector<int> m_vec230;              // +0x230
    std::vector<KokuzoukoElem90> m_vec248;  // +0x248
    KokuzoukoSub260* m_sub260;              // +0x260
    Battle::CharacterFileTable m_char_files;// +0x268
    KokuzoukoStr m_str288;                  // +0x288
    KokuzoukoStr m_arr2a8[7];               // +0x2a8
    KokuzoukoStr m_arr388[7];               // +0x388
    FesReceptionState m_fes468;             // +0x468 (0xa0B)
    unsigned char m_pad508[0x18];           // +0x508
    KokuzoukoStr m_str520;                  // +0x520
    KokuzoukoStr m_str540;                  // +0x540
    KokuzoukoPoly* m_obj560;                // +0x560
    KokuzoukoPoly* m_obj568;                // +0x568
    KokuzoukoPoly* m_obj570;                // +0x570
    unsigned char m_pad578[0x08];           // +0x578
    KokuzoukoPoly* m_obj580;                // +0x580
    KokuzoukoPoly* m_obj588;                // +0x588
    unsigned char m_pad590[0x08];           // +0x590
    KokuzoukoPoly* m_obj598;                // +0x598
    KokuzoukoPoly* m_obj5a0;                // +0x5a0
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
