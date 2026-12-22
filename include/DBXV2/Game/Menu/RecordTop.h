#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
struct RecordPlayerInfo;

// First page of the record screen, with three sub pages.
// Only the parts that RecordMain uses are known. GUESS: method names.
class RecordTop : public OggyBaseSe {
public:
    explicit RecordTop(const RecordPlayerInfo* player);  // 0x1405c4310
    ~RecordTop() override;
    void sub_1405c4840();          // closes it
    void sub_1405c4890(int page);  // opens a sub page
    int sub_140508790();           // folded getter: nonzero when it takes input
    int sub_14057b640();           // folded getter: nonzero when it is open
private:
    unsigned char m_unknown[0x360 - sizeof(OggyBaseSe)];
};
static_assert(sizeof(RecordTop) == 0x360, "page allocation of RecordMain");
}}}
