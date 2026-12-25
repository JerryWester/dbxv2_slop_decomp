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
    int Func84DB30(const unsigned int& index);                          // sub_14084db30
    int Func84DB70(const unsigned int& index);                          // sub_14084db70
    void Func84DBE0(const unsigned int& index, const int& value);       // sub_14084dbe0
};

// GUESS: the save-data object shared_vfunc_14004B9B0 returns. Its flag
// getter folds into CLobbyVfxOwner::vf18 (+0x60 != 0).
struct EmblemSaveData {
    int Func4BD4F0();  // XG::Game::Lobby::CLobbyVfxOwner::vf18
};

struct EmblemSaveSync {
    EmblemTable1* GetTable1();  // sub_14084d850
    EmblemTable2* GetTable2();  // sub_14084d860
};

struct EmblemSaveSystem {
    EmblemSaveSync* Func828C70();  // nt_savesync_140828C70
    EmblemSaveData* GetSaveData(); // shared_vfunc_14004B9B0
};
extern EmblemSaveSystem* g_emblem_sys_8310;  // dat_141568310

class RecordEmblem : public OggyBaseSe {
public:
    ~RecordEmblem() override;
    void sub_1405b4990();  // closes it
    void sub_1405b49a0();  // opens it
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* ctx) override { OggyBase::vf11(ctx); }
    void vf14(const OggyEventPrefix* event) override;
    void vf15(const OggyEventPrefix* event) override;
    void vf17(const OggyEventPrefix* event) override;

private:
    void Func66DBD0();  // sub_14066dbd0
    void Func5B4DD0(std::vector<EmblemEntry>* lists);  // sub_1405b4dd0
    void Func5B5180();                    // sub_1405b5180
    int Func5B68D0(int index);            // sub_1405b68d0
    int Func5B5E50(int index);            // sub_1405b5e50
    int Func5B5540(int index);            // sub_1405b5540
    void Func5B85F0(int value);           // sub_1405b85f0
    void Func5B8180(int value);           // sub_1405b8180
    void Func5B5430(int value);           // sub_1405b5430

    int m_index1f0;                         // +0x1f0
    int m_tab1f4;                           // +0x1f4
    std::vector<EmblemEntry> m_vecs1f8[3];  // +0x1f8
    std::vector<EmblemEntry> m_vec240;      // +0x240
    std::vector<EmblemEntry> m_vec258;      // +0x258
    EmblemStr m_arr270[10];                 // +0x270
    int m_event3b0;                         // +0x3b0 set by vf14
    int m_built3b4;                         // +0x3b4 vf09 built the lists
    Battle::CharacterFileTable m_char_files;// +0x3b8
    const void* m_street_names3d8;          // +0x3d8 StreetNameParam.snp
    EmblemSub3E0* m_sub3e0;                 // +0x3e0
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
