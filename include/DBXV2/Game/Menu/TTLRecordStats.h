#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
struct TTLRecordData;
struct TTLRecordRank;

// Statistics page of the hero colosseum in the record screen, with two sub pages.
// Only the parts that RecordMain uses are known. GUESS: method names.
class TTLRecordStats : public OggyBaseSe {
public:
    TTLRecordStats(const TTLRecordData* data, const TTLRecordRank* rank);  // 0x1408ca030
    ~TTLRecordStats() override;
    int sub_1408ca4c0();           // nonzero when it takes input
    void sub_1408ca4d0();          // closes it
    void sub_1408ca4e0(int page);  // opens a sub page
private:
    unsigned char m_unknown[0x280 - sizeof(OggyBaseSe)];
};
static_assert(sizeof(TTLRecordStats) == 0x280, "page allocation of RecordMain");
}}}
