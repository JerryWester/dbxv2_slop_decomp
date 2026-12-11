#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Menu/FesReceptionState.h"
#include "Game/Menu/Kokuzouko.h"
#include "Game/Menu/OggyBaseSe.h"
#include "XG/Heap.h"
#include <vector>

namespace XG {
namespace Game {
namespace Menu {

class XV1Kokuzouko : public OggyBaseSe {
public:
    ~XV1Kokuzouko() override;
    void vf03() override;

private:
    void Func66DBD0();  // sub_14066dbd0
    void Func2C7810();  // sub_1402c7810

    unsigned char m_pad1f0[0x20];           // +0x1f0
    std::vector<int> m_vec218;              // +0x218
    std::vector<int> m_vec230;              // +0x230
    std::vector<KokuzoukoElem90> m_vec248;  // +0x248
    KokuzoukoSub260* m_sub260;              // +0x260
    Battle::CharacterFileTable m_char_files;// +0x268
    KokuzoukoStr m_str288;                  // +0x288
    KokuzoukoStr m_arr2a8[7];               // +0x2a8
    KokuzoukoStr m_arr388[7];               // +0x388
    FesReceptionState m_fes468;             // +0x468 (0xa0B)
    unsigned char m_pad500[0x10];           // +0x500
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
