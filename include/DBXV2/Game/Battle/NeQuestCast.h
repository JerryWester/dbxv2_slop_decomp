#pragma once
#include <vector>
#include "XG/Heap.h"
#include "XG/Monitor.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Battle {

class NeQuestCastBase {
public:
    virtual ~NeQuestCastBase() {}

protected:
    XG::Monitor m_monitor;       // +0x08 (0x28B)
    unsigned char m_pad30[0x10]; // +0x30..+0x40
};

struct NeElem88 { unsigned char m_data[0x88]; };
struct NeElem30 { unsigned char m_data[0x30]; };
struct NeElem38 { unsigned char m_data[0x38]; };
struct NeElem34 { unsigned char m_data[0x34]; };
struct NeElem3C { unsigned char m_data[0x3c]; };

struct NeSub38 {
    ~NeSub38();  // sub_140209920
    unsigned char m_data[0x38];
};

class NeQuestCast : public NeQuestCastBase, public XG::Singleton<NeQuestCast> {
public:
    virtual ~NeQuestCast();

private:
    std::vector<NeElem88> m_vec048;  // +0x048
    std::vector<NeElem30> m_vec060;  // +0x060
    std::vector<NeElem30> m_vec078;  // +0x078
    std::vector<NeElem38> m_vec090;  // +0x090
    std::vector<NeElem38> m_vec0a8;  // +0x0a8
    std::vector<NeElem38> m_vec0c0;  // +0x0c0
    std::vector<NeElem34> m_vec0d8;  // +0x0d8
    std::vector<NeElem3C> m_vec0f0;  // +0x0f0
    std::vector<NeElem34> m_vec108;  // +0x108
    NeSub38 m_sub120;                // +0x120
    NeSub38 m_sub158;                // +0x158
    NeSub38 m_sub190;                // +0x190
    NeSub38 m_sub1c8;                // +0x1c8
    NeSub38 m_sub200;                // +0x200
    NeSub38 m_sub238;                // +0x238
    NeSub38 m_sub270;                // +0x270
    NeSub38 m_sub2a8;                // +0x2a8
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
