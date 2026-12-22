#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
struct RecordStatsData;

// Battle statistics page of the record screen, with two sub pages.
// Only the parts that RecordMain uses are known. GUESS: method names.
class RecordStats : public OggyBaseSe {
public:
    explicit RecordStats(const RecordStatsData* data);  // 0x1405c1020
    ~RecordStats() override;
    void sub_1405c12c0();          // closes it
    void sub_1405c12d0(int page);  // opens a sub page
    int sub_14057b640();           // folded getter: nonzero when it takes input
private:
    unsigned char m_unknown[0x510 - sizeof(OggyBaseSe)];
};
static_assert(sizeof(RecordStats) == 0x510, "page allocation of RecordMain");
}}}
