#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
struct RecordStatsData;

// Page of the record screen that lists the masters.
// Only the parts that RecordMain uses are known. GUESS: method and member names.
class RecordMaster : public OggyBaseSe {
public:
    explicit RecordMaster(const RecordStatsData* data);  // 0x1405bf930
    ~RecordMaster() override;
    void sub_1405bfd40();  // closes it
    void sub_1405bfd70();  // opens it
    int IsInputEnabled() const { return m_input_enabled7a8; }
private:
    unsigned char m_unknown[0x7a8 - sizeof(OggyBaseSe)];
    int m_input_enabled7a8;
    unsigned char m_unknown7ac[0xad0 - 0x7ac];
};
static_assert(sizeof(RecordMaster) == 0xad0, "page allocation of RecordMain");
}}}
