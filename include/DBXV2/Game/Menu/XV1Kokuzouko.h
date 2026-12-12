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
    XV1Kokuzouko(int mode, int arg2, int value, int arg4);
    ~XV1Kokuzouko() override;
    void vf03() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* ctx) override;
    void vf14(const OggyEventPrefix* event) override;
    void vf15(const OggyEventPrefix* event) override;
    void vf17(const OggyEventPrefix* event) override;

private:
    typedef void (XV1Kokuzouko::*Proc)();

    void Func66DBD0();  // sub_14066dbd0
    void Func2C7810();  // sub_1402c7810
    void Func5513F0();  // sub_1405513f0
    void Func551900(int arg);  // sub_140551900
    void Func5521E0(int arg);  // sub_1405521e0
    void Func552440(int arg);  // sub_140552440
    void Func552740(int arg);  // sub_140552740
    void Func553810(int page, int value, int id);  // sub_140553810
    void Func553E10(float elapsed);  // sub_140553e10
    void Proc554050();  // sub_140554050

    // Inlined into slot 17 (Kokuzouko calls its equivalent out of line).
    void ShowPage(int page, int arg) {
        switch (page) {
        case 0:
            Func5521E0(arg);
            break;
        case 1:
            Func552740(arg);
            break;
        case 2:
            Func552440(0);  // page 2 always starts from 0
            break;
        }
    }

    int m_mode1f0;                          // +0x1f0
    int m_value1f4;                         // +0x1f4
    int m_unk1f8;                           // +0x1f8
    int m_unk1fc;                           // +0x1fc
    Proc m_proc200;                         // +0x200 (0x10B)
    std::vector<int> m_vec218;              // +0x210
    std::vector<int> m_vec230;              // +0x228
    std::vector<KokuzoukoElem90> m_vec248;  // +0x240
    KokuzoukoSub260* m_sub260;              // +0x258
    Battle::CharacterFileTable m_char_files;// +0x260
    std::wstring m_str288;                  // +0x280
    std::wstring m_arr2a8[7];               // +0x2a0
    std::wstring m_arr388[7];               // +0x380
    FesReceptionState m_fes468;             // +0x460 (0xa0B)
    int m_values500[3];                     // +0x500, indexed by mode
    int m_unk50c;                           // +0x50c
    std::wstring m_str520;                  // +0x510
    std::wstring m_str540;                  // +0x530
    KokuzoukoPoly* m_obj560;                // +0x550
    KokuzoukoPoly* m_obj568;                // +0x558
    CmnDialog* m_dialog570;                 // +0x560
    int m_unk568;                           // +0x568
    int m_pad56c;                           // +0x56c
    OggyBase* m_obj580;                     // +0x570
    OggyBase* m_zeny_select588;             // +0x578
    int m_unk580;                           // +0x580
    int m_pad584;                           // +0x584
    OggyBase* m_zeny_window598;             // +0x588
    OggyBase* m_obj5a0;                     // +0x590
    void* m_unk598;                         // +0x598
    void* m_unk5a0;                         // +0x5a0
    int m_unk5a8;                           // +0x5a8
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
