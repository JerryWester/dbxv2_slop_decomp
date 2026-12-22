#pragma once
#include "Game/Menu/OggyBase.h"

namespace XG { namespace Game { namespace Menu {
struct RecordPlayerInfo;

// Header of the record screen; it stays open while the pages change.
// Only the parts that RecordMain uses are known. GUESS: method names.
class RecordStatus : public OggyBase {
public:
    RecordStatus(const RecordPlayerInfo* player, int target_type);  // 0x1405c22b0
    ~RecordStatus() override;
    void sub_1405c2570(int value);  // closes it
    void sub_1405c25a0();           // opens it
private:
    unsigned char m_unknown[0x2a0 - sizeof(OggyBase)];
};
static_assert(sizeof(RecordStatus) == 0x2a0, "page allocation of RecordMain");
}}}
