#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
class DArtOptionUI;

// List of the music in the digital art book. RTTI names OggyBaseSe and
// Single<DArtSoundMenu> (+0x1f0) as the parents. GUESS: method and member names.
class DArtSoundMenu : public OggyBaseSe, public Common::Procedure::Single<DArtSoundMenu> {
public:
    DArtSoundMenu();                                  // 0x1404dc190
    ~DArtSoundMenu() override;                        // ??_G 0x1404dc340
    void vf09(float elapsed) override;                // folded: 0x1404dcad0
    void vf11(Eva::EmDrawContext* context) override;  // folded: 0x1404dc3e0
    int IsFinished();                                 // folded: 0x1403bdba0

private:
    void StateOpen();    // 0x1404dc4c0: uses the save system, not written
    void StateStart();   // 0x1404dc640
    void StateSelect();  // 0x1404dc6d0: uses the save system, not written
    void StateClose();   // 0x1404dc400
    void StateDone();    // folded: 0x14001f580

    void SetTitles();           // 0x1404dcb10: not read, may show which tracks are locked
    void SetGuide(int track);   // 0x1404dcc80, no guide for -1

    int m_is_finished238;
    int m_track23c;  // GUESS: the track that plays, -1 without one
    DArtOptionUI* m_option240;
};
static_assert(sizeof(DArtSoundMenu) == 0x250, "end of the option panel, aligned");
} } }
