#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "XG/Heap.h"
#include <string>
#include <vector>

namespace XG {
namespace Game {
namespace Menu {

// GUESS: names. The 0x20-byte members are std::wstring: both destructors
// called for them (sub_1401b9fe0, sub_140049330) free cap*2+2 bytes through
// XG::HeapFree past the 7-character small-string buffer. Other members are
// opaque, typed only by size and the out-of-line destructor ~Result calls.

// Element pair of two 0x20 members; destructor sub_1402ad040. The inline
// constructor is emitted in this TU (0x1405c8850) for the eh vector
// constructor call over the two pair arrays.
struct ResultPair58 {
    ResultPair58() : m_str00(L""), m_str20(L""), m_ptr40(nullptr), m_ptr48(nullptr), m_value50(-1) {}
    ~ResultPair58();
    std::wstring m_str00;  // +0x00
    std::wstring m_str20;  // +0x20
    void* m_ptr40;         // +0x40
    void* m_ptr48;         // +0x48
    int m_value50;         // +0x50
};

// Three 0x20 members with an implicitly defined destructor, emitted in this
// TU (0x1405c8f80) for the eh vector destructor call over m_slots60.
struct ResultSlot60 {
    std::wstring m_str00;  // +0x00
    std::wstring m_str20;  // +0x20
    std::wstring m_str40;  // +0x40
};

// 16-byte element of the state's +0x88 sequence (vf17 pages through it).
struct ResultEntry10 {
    unsigned char m_data[0x10];
};

struct ResultSeq18 {
    ResultSeq18() : m_begin(nullptr), m_end(nullptr), m_cap(nullptr) {}
    void* m_begin;
    void* m_end;
    void* m_cap;
};

// The same out-of-line destructor and Reset serve TtlBtlHudResult's state.
// The owner's constructor builds it inline: thirteen zeroed sequences, then
// Reset, which the owner's EH map treats as non-throwing.
struct ResultState1A8 {
    ResultState1A8() { Reset(); }
    ~ResultState1A8();      // sub_140231260
    void Reset() noexcept;  // sub_1402314d0
    unsigned char m_unknown00[0x70];
    ResultSeq18 m_seq70;
    std::vector<ResultEntry10> m_pages88;  // +0x88 (owner +0x2a0)
    ResultSeq18 m_seqa0;
    ResultSeq18 m_seqb8;
    ResultSeq18 m_seqd0;
    ResultSeq18 m_seqe8;
    ResultSeq18 m_seq100;
    ResultSeq18 m_seq118;
    ResultSeq18 m_seq130;
    ResultSeq18 m_seq148;
    ResultSeq18 m_seq160;
    ResultSeq18 m_seq178;
    ResultSeq18 m_seq190;
};
static_assert(sizeof(ResultState1A8) == 0x1a8, "required state extent");

// RTTI: OggyBaseSe-derived children (allocation sizes 0x220 and 0x200).
class LevelUp : public OggyBaseSe {
public:
    LevelUp();  // sub_14055cb10
    ~LevelUp() override;
private:
    unsigned char m_unknown1f0[0x30];
};
static_assert(sizeof(LevelUp) == 0x220, "observed level-up allocation");

class PopupEventScore : public OggyBaseSe {
public:
    PopupEventScore();  // sub_140675380
    ~PopupEventScore() override;
private:
    unsigned char m_unknown1f0[0x10];
};
static_assert(sizeof(PopupEventScore) == 0x200, "observed score allocation");

class Result : public OggyBaseSe {
public:
    explicit Result(void* owner);
    ~Result() override;
    void vf11(Eva::EmDrawContext* ctx) override;
    void vf17(const OggyEventPrefix* event) override;

private:
    int m_unk1f0;                       // +0x1f0
    int m_unk1f4;                       // +0x1f4
    int m_unk1f8;                       // +0x1f8
    int m_page1fc;                      // +0x1fc
    int m_row200;                       // +0x200
    int m_unk204;                       // +0x204
    int m_flag208;                      // +0x208
    int m_unk20c;                       // +0x20c
    int m_unk210;                       // +0x210
    int m_unk214;                       // +0x214
    ResultState1A8 m_state218;          // +0x218..+0x3c0
    ResultSlot60 m_slots60[36];         // +0x3c0..+0x1140
    ResultPair58 m_pairs1140[3];        // +0x1140..+0x1248
    ResultPair58 m_pairs1248[3];        // +0x1248..+0x1350
    std::wstring m_strs1350[6];         // +0x1350..+0x1410
    std::wstring m_strs1410[6];         // +0x1410..+0x14d0
    unsigned char m_pad14d0[0x14];      // +0x14d0
    int m_unk14e4;                      // +0x14e4
    int m_unk14e8;                      // +0x14e8
    int m_unk14ec;                      // +0x14ec
    int m_unk14f0;                      // +0x14f0
    int m_unk14f4;                      // +0x14f4
    int m_unk14f8;                      // +0x14f8
    int m_unk14fc;                      // +0x14fc
    OggyBase* m_child1500;              // +0x1500 title
    OggyBase* m_child1508;              // +0x1508 button guide
    OggyBase* m_child1510;              // +0x1510 level up
    OggyBase* m_child1518;              // +0x1518 result popup
    OggyBase* m_child1520;              // +0x1520 result popup
    OggyBase* m_child1528;              // +0x1528 item popup
    OggyBase* m_child1530;              // +0x1530 event score popup
    OggyBase* m_child1538;              // +0x1538
    OggyBase* m_child1540;              // +0x1540
    OggyBase* m_child1548;              // +0x1548 guide window
    OggyBase* m_child1550;              // +0x1550 dialog
    OggyBase* m_child1558;              // +0x1558 dialog
    OggyBase* m_child1560;              // +0x1560 dialog
    OggyBase* m_child1568;              // +0x1568 dialog
    OggyBase* m_child1570;              // +0x1570 item popup
    OggyBase* m_child1578;              // +0x1578
    void* m_owner1580;                  // +0x1580
    unsigned char m_pad1588[0x08];      // +0x1588
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
