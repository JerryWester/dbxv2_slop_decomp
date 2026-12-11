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

// Versus loading screen. RTTI/table shape beyond the destructor is not
// reviewed here; Menu::Load supplies the base through +0x1f0.
class LoadVs : public Load {
public:
    ~LoadVs() override;

private:
    void ReleaseParts();  // GUESS: name. sub_140566ca0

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
    unsigned char m_paddd8[0x2c8];              // +0xdd8
    LoadVsChild* m_child10a0;                   // +0x10a0
    LoadVsChild* m_child10a8;                   // +0x10a8
    int m_flag10b0;                             // +0x10b0
    Common::SamplerManager m_sampler;           // +0x10b8
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
