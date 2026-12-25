#pragma once

#include "Game/Common/EgcConverter.h"

namespace XG {
namespace Game {
namespace Quest {

// GUESS: one flow script record (0xc4 bytes) of table 0.
struct ArchiveFlowScriptRecord {
    int m_id00;
    int m_others04;        // for a character that is no partner
    int m_partners08[47];  // by partner
};

// RTTI ArchiveFlowScript (vtable dat_141111940): an EGC archive of the
// quest flow scripts. GUESS: method names.
class ArchiveFlowScript : public Common::EgcConverter {
public:
    ArchiveFlowScript();             // 0x1407fbf50
    virtual ~ArchiveFlowScript() {}  // deleting 0x1407fbf80

    const ArchiveFlowScriptRecord* FindRecord(int id);  // 0x1407fbfd0
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
