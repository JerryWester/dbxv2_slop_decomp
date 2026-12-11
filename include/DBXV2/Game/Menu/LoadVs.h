#pragma once
#include "Game/Menu/Load.h"  // first: later SDK headers define an "interface" macro
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/SamplerManager.h"
#include "XG/Heap.h"
#include <string>

namespace XG {
namespace Eva { class EmTexture; }
namespace Game {
namespace Menu {

// GUESS: names. 0xd0-byte table entry: five std::wstring members with an
// implicitly defined destructor, emitted in this TU (0x1405640a0) for the eh
// vector destructor call over LoadVs::m_entries628. The bytes around the
// strings are untouched by that destructor.
struct LoadVsEntryD0 {
    unsigned char m_unk00[0x10];  // +0x00
    std::wstring m_str10;         // +0x10
    std::wstring m_str30;         // +0x30
    std::wstring m_str50;         // +0x50
    std::wstring m_str70;         // +0x70
    std::wstring m_str90;         // +0x90
    unsigned char m_unkb0[0x20];  // +0xb0
};

class LoadVsChild {
public:
    virtual ~LoadVsChild();
};

// GUESS: name. Six per-player objects at LoadVs+0xdd8; slot 34 is called
// with 0 when the screen is skipped.
class LoadVsPlayerObj {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void vf20() = 0;
    virtual void vf21() = 0;
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;
    virtual void vf25() = 0;
    virtual void vf26() = 0;
    virtual void vf27() = 0;
    virtual void vf28() = 0;
    virtual void vf29() = 0;
    virtual void vf30() = 0;
    virtual void vf31() = 0;
    virtual void vf32() = 0;
    virtual void vf33() = 0;
    virtual void vf34(int value) = 0;  // +0x110
};

// GUESS: name. Global system at dat_1415681c0; only the flags word is used here.
struct LoadVsSystem {
    unsigned char m_pad00[0x24];
    unsigned int m_flags24;  // +0x24
};

// Versus loading screen. RTTI/table shape beyond the destructor is not
// reviewed here; Menu::Load supplies the base through +0x1f0.
class LoadVs : public Load {
public:
    ~LoadVs() override;
    void vf17(const OggyEventPrefix* event) override;
    void vf20(Eva::EmDrawContext* context) override;
    void vf21() override;
    int vf22() override;

private:
    void ReleaseParts();  // GUESS: name. sub_140566ca0
    void DrawPlayers(Eva::EmDrawContext* context);  // GUESS: name. sub_140564c30

    Battle::CharacterFileTable m_chara_files;   // +0x1f0 (0x20B)
    void* m_buf210;                             // +0x210 (heap block)
    void* m_buf218;                             // +0x218 (heap block)
    unsigned char m_pad220[0xd0];               // +0x220
    unsigned int m_canvas_ids[6];               // +0x2f0 (-1 = none)
    std::wstring m_strs308[6];                  // +0x308
    std::wstring m_strs3c8[6];                  // +0x3c8
    std::wstring m_strs488[6];                  // +0x488
    std::wstring m_strs548[6];                  // +0x548
    std::wstring m_str608;                      // +0x608
    LoadVsEntryD0 m_entries628[6];              // +0x628..+0xb08
    std::wstring m_strsb08[18];                 // +0xb08..+0xd48
    Eva::EmTexture* m_textures[18];             // +0xd48..+0xdd8
    LoadVsPlayerObj* m_players[6];              // +0xdd8
    unsigned char m_pade08[0xf8];               // +0xe08
    int m_statef00;                             // +0xf00
    unsigned char m_padf04[0x19c];              // +0xf04
    Load* m_child10a0;                          // +0x10a0
    LoadVsChild* m_child10a8;                   // +0x10a8
    int m_flag10b0;                             // +0x10b0
    Common::SamplerManager m_sampler;           // +0x10b8
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
