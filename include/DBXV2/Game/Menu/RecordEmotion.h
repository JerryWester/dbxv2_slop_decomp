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

struct RecordEmotion518Elem {
    int m_unk00;
};

struct RecordSaveData {
    void Func8375D0(int index, int flag);  // sub_1408375d0
    void Func837530(int index, int flag);  // sub_140837530
};

struct RecordSaveSystem {
    void Func828C70();               // nt_savesync_140828C70
    RecordSaveData* GetSaveData();   // shared_vfunc_14004B9B0
};
extern RecordSaveSystem* g_record_sys_8310;  // dat_141568310

class RecordEmotion : public OggyBaseSe {
public:
    virtual ~RecordEmotion();

private:
    void Func66DBD0();  // sub_14066dbd0

    unsigned char m_pad1f0[0x08];                 // +0x1f0
    std::vector<RecordEmotionEntry> m_vec1f8;     // +0x1f8
    std::vector<RecordEmotionEntry> m_vec210;     // +0x210
    RecordEmotionStr m_arr228[10];                // +0x228
    RecordEmotionStr m_arr368[10];                // +0x368
    unsigned char m_pad4a8[0x10];                 // +0x4a8
    Battle::CharacterFileTable m_char_files;      // +0x4b8
    RecordEmotionSub4D8* m_sub4d8;                // +0x4d8
    unsigned char m_pad4e0[0x38];                 // +0x4e0
    std::vector<RecordEmotion518Elem> m_vec518;   // +0x518
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
