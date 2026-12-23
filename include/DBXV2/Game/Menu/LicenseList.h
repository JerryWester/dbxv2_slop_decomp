#pragma once
#include "Game/Common/Procedure/Single.h"

namespace XG { namespace Game {
namespace Battle { class CharacterFileHandle; }
namespace Menu {
class Eula;

// Menu step that shows the list of the licenses in a window of the class Eula.
// RTTI names Single<LicenseList> as the parent. GUESS: method and member names.
class LicenseList : public Common::Procedure::Single<LicenseList> {
public:
    LicenseList();            // 0x14055dd70
    ~LicenseList() override;  // expanded in ??_G 0x14055dea0

private:
    void StateOpen();  // 0x14055dfd0
    void StateShow();  // 0x14055df30

    Battle::CharacterFileHandle* m_file48;  // released here, never requested
    Eula* m_window50;
    int m_isFinished58;
};
static_assert(sizeof(LicenseList) == 0x60, "end of the members");
} } }
