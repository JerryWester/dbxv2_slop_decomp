#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Menu/OggyBaseSe.h"
#include "XG/Heap.h"
#include <vector>

namespace XG {
namespace Game {
namespace Menu {

struct RecordEmotionEntry {
    int m_unk00;
    int m_unk04;
    int m_unk08;
    int m_unk0c;
};

struct RecordEmotionStr {
    ~RecordEmotionStr();  // sub_140049330
    unsigned char m_data[0x20];
};

struct RecordEmotionSub20 {
    ~RecordEmotionSub20();  // sub_1401b9fe0
    unsigned char m_data[0x20];
};

struct RecordEmotionSub4D8 {
    RecordEmotionStr m_arr000[69];   // +0x000
    RecordEmotionStr m_arr8a0[6];    // +0x8a0
    RecordEmotionStr m_arr960[8];    // +0x960
    RecordEmotionStr m_arra60[3];    // +0xa60
    RecordEmotionStr m_arrac0[12];   // +0xac0
    RecordEmotionSub20 m_subc40;     // +0xc40
    RecordEmotionSub20 m_subc60;     // +0xc60
    RecordEmotionSub20 m_subc80;     // +0xc80
    RecordEmotionSub20 m_subca0;     // +0xca0
    RecordEmotionSub20 m_subcc0;     // +0xcc0
    RecordEmotionSub20 m_subce0;     // +0xce0
};

// vf09 scans these with a 0x14 stride and compares +0x04 with an id.
struct RecordEmotion518Elem {
    int m_unk00;
    int m_id04;
    int m_unk08;
    int m_unk0c;
    int m_unk10;
};

struct RecordSaveData {
    void Func8375D0(int index, int flag);  // sub_1408375d0
    void Func837530(int index, int flag);  // sub_140837530
    int Func834CB0(int index);             // sub_140834cb0
    int Func834C50(int index);             // sub_140834c50
};

// GUESS: what sub_140828b40 returns; its accessor folds into an identity
// function (ret_this_140020B50).
struct RecordAccessory {
    RecordAccessory* Get();           // ret_this_140020B50
    int Func829130(int index);        // sub_140829130
};

struct RecordSaveSystem {
    void Func828C70();               // nt_savesync_140828C70
    RecordSaveData* GetSaveData();   // shared_vfunc_14004B9B0
    RecordAccessory* Func828B40(int index);  // nt_multi_accessory_phase0_140828B40
};
extern RecordSaveSystem* g_record_sys_8310;  // dat_141568310

class RecordEmotion : public OggyBaseSe {
public:
    virtual ~RecordEmotion();
    void vf09(float elapsed) override;
    void vf14(const OggyEventPrefix* event) override;
    void vf15(const OggyEventPrefix* event) override;

private:
    void Func66DBD0();  // sub_14066dbd0
    void Func5B9630(int index, int value);  // sub_1405b9630
    void Func5BA2E0(int arg);               // sub_1405ba2e0

    int m_index1f0;                               // +0x1f0
    int m_tab1f4;                                 // +0x1f4 0 or 1 picks the bit vf14 sets
    std::vector<RecordEmotionEntry> m_vec1f8;     // +0x1f8
    std::vector<RecordEmotionEntry> m_vec210;     // +0x210
    RecordEmotionStr m_arr228[10];                // +0x228
    RecordEmotionStr m_arr368[10];                // +0x368
    unsigned char m_pad4a8[0x04];                 // +0x4a8
    unsigned int m_bits4ac;                       // +0x4ac set by vf14
    int m_built4b0;                               // +0x4b0 vf09 built the lists
    unsigned char m_pad4b4[0x04];                 // +0x4b4
    Battle::CharacterFileTable m_char_files;      // +0x4b8
    RecordEmotionSub4D8* m_sub4d8;                // +0x4d8
    unsigned char m_pad4e0[0x38];                 // +0x4e0
    std::vector<RecordEmotion518Elem> m_vec518;   // +0x518
    unsigned char m_pad530[0x400];                // +0x530
    int m_value930;                               // +0x930 read from the UI by vf09
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
