#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "XG/Heap.h"
#include <string>

namespace XG {
namespace Game {
namespace Menu {

// GUESS: names. The 0x20-byte members are std::wstring: both destructors
// called for them (sub_1401b9fe0, sub_140049330) free cap*2+2 bytes through
// XG::HeapFree past the 7-character small-string buffer. Other members are
// opaque, typed only by size and the out-of-line destructor ~Result calls.

// Element pair of two 0x20 members; destructor sub_1402ad040.
struct ResultPair58 {
    ~ResultPair58();
    unsigned char m_data[0x58];
};

// Three 0x20 members with an implicitly defined destructor, emitted in this
// TU (0x1405c8f80) for the eh vector destructor call over m_slots60.
struct ResultSlot60 {
    std::wstring m_str00;  // +0x00
    std::wstring m_str20;  // +0x20
    std::wstring m_str40;  // +0x40
};

struct ResultState1A8 {
    ~ResultState1A8();  // sub_140231260
    unsigned char m_data[0x1a8];
};

class ResultChild {
public:
    virtual ~ResultChild();
};

class Result : public OggyBaseSe {
public:
    ~Result() override;

private:
    unsigned char m_pad1f0[0x28];       // +0x1f0
    ResultState1A8 m_state218;          // +0x218..+0x3c0
    ResultSlot60 m_slots60[36];         // +0x3c0..+0x1140
    ResultPair58 m_pairs1140[3];        // +0x1140..+0x1248
    ResultPair58 m_pairs1248[3];        // +0x1248..+0x1350
    std::wstring m_strs1350[6];         // +0x1350..+0x1410
    std::wstring m_strs1410[6];         // +0x1410..+0x14d0
    unsigned char m_pad14d0[0x30];      // +0x14d0
    ResultChild* m_child1500;           // +0x1500
    ResultChild* m_child1508;           // +0x1508
    ResultChild* m_child1510;           // +0x1510
    ResultChild* m_child1518;           // +0x1518
    ResultChild* m_child1520;           // +0x1520
    ResultChild* m_child1528;           // +0x1528
    ResultChild* m_child1530;           // +0x1530
    ResultChild* m_child1538;           // +0x1538
    ResultChild* m_child1540;           // +0x1540
    ResultChild* m_child1548;           // +0x1548
    ResultChild* m_child1550;           // +0x1550
    ResultChild* m_child1558;           // +0x1558
    ResultChild* m_child1560;           // +0x1560
    ResultChild* m_child1568;           // +0x1568
    ResultChild* m_child1570;           // +0x1570
    ResultChild* m_child1578;           // +0x1578
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
