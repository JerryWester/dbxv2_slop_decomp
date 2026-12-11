#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Menu/OggyBaseSe.h"
#include "XG/Heap.h"
#include <vector>

namespace XG {
namespace Game {
namespace Menu {

struct EmblemEntry {
    int m_unk00;
    int m_unk04;
    int m_unk08;
    int m_unk0c;
    int m_unk10;
};

struct EmblemStr {
    ~EmblemStr();  // sub_140049330
    unsigned char m_data[0x20];
};

struct EmblemSub20 {
    ~EmblemSub20();  // sub_1401b9fe0
    unsigned char m_data[0x20];
};

struct EmblemSub3E0 {
    EmblemStr m_arr000[69];   // +0x000
    EmblemStr m_arr8a0[6];    // +0x8a0
    EmblemStr m_arr960[8];    // +0x960
    EmblemStr m_arra60[3];    // +0xa60
    EmblemStr m_arrac0[12];   // +0xac0
    EmblemSub20 m_subc40;     // +0xc40
    EmblemSub20 m_subc60;     // +0xc60
    EmblemSub20 m_subc80;     // +0xc80
    EmblemSub20 m_subca0;     // +0xca0
    EmblemSub20 m_subcc0;     // +0xcc0
    EmblemSub20 m_subce0;     // +0xce0
};

struct EmblemTable1 {
    void Func84DC20(const unsigned int& index, const int& flag);  // sub_14084dc20
};

struct EmblemTable2 {
    void Func84DC60(const unsigned int& index, const unsigned int& value);  // sub_14084dc60
};

struct EmblemSaveSync {
    EmblemTable1* GetTable1();  // sub_14084d850
    EmblemTable2* GetTable2();  // sub_14084d860
};

struct EmblemSaveSystem {
    EmblemSaveSync* Func828C70();  // nt_savesync_140828C70
};
extern EmblemSaveSystem* g_emblem_sys_8310;  // dat_141568310

class RecordEmblem : public OggyBaseSe {
public:
    ~RecordEmblem() override;

private:
    void Func66DBD0();  // sub_14066dbd0

    unsigned char m_pad1f0[0x08];           // +0x1f0
    std::vector<EmblemEntry> m_vecs1f8[3];  // +0x1f8
    std::vector<EmblemEntry> m_vec240;      // +0x240
    std::vector<EmblemEntry> m_vec258;      // +0x258
    EmblemStr m_arr270[10];                 // +0x270
    unsigned char m_pad3b0[0x08];           // +0x3b0
    Battle::CharacterFileTable m_char_files;// +0x3b8
    unsigned char m_pad3d8[0x08];           // +0x3d8
    EmblemSub3E0* m_sub3e0;                 // +0x3e0
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
