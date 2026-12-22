#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
// Record screen of one player. Only the parts that its users touch are known;
// RTTI also names Agent::Client::ISearchListener as a parent (at 0x1f0).
// GUESS: method and argument names.
class RecordMain : public OggyBaseSe {
public:
    RecordMain(int type, unsigned __int64 target_id, int target_type, int value4, int value5, int value6,
               int value7, int value8);  // 0x1405ba790
    ~RecordMain() override;
    int GetResult();                     // 0x140554da0
    int sub_14029c0d0();                 // folded getter
private:
    unsigned char m_unknown[0x3f0 - sizeof(OggyBaseSe)];
};
static_assert(sizeof(RecordMain) == 0x3f0, "record screen allocation");
}}}
