#pragma once
#include "Eva/EmMath.h"
#include <array>
#include <vector>

namespace XG {
namespace Game {
namespace Battle {

class TtlBtlHudMiniGameOwnedBase {
public:
    virtual ~TtlBtlHudMiniGameOwnedBase();
};

class TtlBtlHudMiniGamePanel {
public:
    TtlBtlHudMiniGamePanel();
    virtual ~TtlBtlHudMiniGamePanel();

private:
    void Reset();
    void ReleasePanels();
    int m_unk10;                                         // 0x10 (after 8-byte align(16) pad at 0x08)
    int m_unk14;                                         // 0x14
    int m_unk18;                                         // 0x18
    TtlBtlHudMiniGameOwnedBase* m_unk20[6];              // 0x20..0x4f
    int m_unk50[6];                                      // 0x50..0x67
    unsigned short m_unk68;                              // 0x68
    int m_unk6c;                                         // 0x6c
    std::vector<unsigned char> m_unk70;                  // 0x70..0x87
    unsigned char m_unk88;                               // 0x88
    Eva::EmVector m_unk90;                               // 0x90..0x9f
    int m_unka0;                                         // 0xa0
    int m_unka4;                                         // 0xa4
    int m_unka8;                                         // 0xa8
    int m_unkac;                                         // 0xac
    int m_unkb0;                                         // 0xb0
    int m_unkb4;                                         // 0xb4
    int m_unkb8;                                         // 0xb8
    int m_unkbc;                                         // 0xbc
    int m_unkc0;                                         // 0xc0
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
