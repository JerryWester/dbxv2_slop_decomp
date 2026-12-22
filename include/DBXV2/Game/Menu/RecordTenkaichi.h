#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
struct RecordStatsData;
struct RecordPlayerInfo;

// Tournament page of the record screen; it exists only while the player is online.
// Only the parts that RecordMain uses are known. GUESS: method and member names.
class RecordTenkaichi : public OggyBaseSe {
public:
    RecordTenkaichi(const RecordStatsData* data, const RecordPlayerInfo* player);  // 0x1405c35f0
    ~RecordTenkaichi() override;
    void sub_1405c3be0();  // closes it
    void sub_1405c3c20();  // opens it
    int IsInputEnabled() const { return m_input_enabled700; }
private:
    unsigned char m_unknown[0x700 - sizeof(OggyBaseSe)];
    int m_input_enabled700;
    unsigned char m_unknown704[0x9f0 - 0x704];
};
static_assert(sizeof(RecordTenkaichi) == 0x9f0, "page allocation of RecordMain");
}}}
