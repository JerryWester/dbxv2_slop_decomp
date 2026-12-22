#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {


// Page of the record screen that is only opened for the player's own record.
// Only the parts that RecordMain uses are known. GUESS: method names.
class RecordXvs : public OggyBaseSe {
public:
    RecordXvs();  // 0x1405c6750
    ~RecordXvs() override;
    void sub_1405c6d00();  // closes it
    void sub_1405c6d20();  // opens it
    void sub_1405c6d70(int first, int second, int third, int fourth, int fifth);
private:
    unsigned char m_unknown[0x320 - sizeof(OggyBaseSe)];
};
static_assert(sizeof(RecordXvs) == 0x320, "page allocation of RecordMain");
}}}
