#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Game/Menu/OsqArchiveUI1.h"
#include "Game/Menu/OsqArchiveUI2.h"
#include "Game/Menu/OsqArchiveUI3.h"
#include "Game/Menu/OsqViewParam.h"

namespace XG { namespace Game { namespace Menu {
class ButtonGuide;
class OsqSound;

// The map with the chapters of the offline story quests: the player moves a cursor over the
// chapters and chooses one. Owned by OnlineScenario together with OsqDetail. RTTI names
// Single<OsqArchive> as the only parent. Partial: opening the map, filling it and moving the
// cursor are not part of this unit. GUESS: all names.
class OsqArchive : public Common::Procedure::Single<OsqArchive> {
public:
    OsqArchive();                         // 0x140631650
    ~OsqArchive() override;               // 0x140631760, ??_G 0x140631820

    void Draw(Eva::EmDrawContext* ctx);   // 0x140631f40
    void Load();                          // 0x140631fb0
    void Unload();                        // 0x140632010
    unsigned int GetChapter();            // 0x1406320c0
    int IsChosen();                       // 0x1406320d0
    void Resume();                        // 0x1406320e0, lets the player choose again
    void RequestLeave();                  // 0x140632cd0, ends the choice from outside
    // Folded or not part of the unit; named after the members they fit.
    int GetChoice();                      // 0x1401fd680, m_choice58
    int IsHidden();                       // 0x1402b3150, m_is_hidden60
    void Cancel();                        // 0x140473550, ends the map from outside

private:
    // What ended the choice.
    enum Choice { kChoiceButton40000, kChoiceDecide, kChoiceLeave, kChoiceNone };

    void UpdateScroll();                  // 0x1406318b0
    void UpdateStage();                   // 0x140631b60

    void StateFinish();                   // 0x140632140, hides everything
    void StateLoad();                     // 0x1406321a0
    void StateStart();                    // 0x140632300
    void StateEndBack();                  // 0x1406324c0
    void StateEnd();                      // 0x1406325e0
    void StateChoose();                   // 0x140632a20
    // External: moves the cursor, returns whether the chapter changed.
    int sub_140631bd0(unsigned int* chapter, int* column);
    // External: marks a chapter and restores the look of the old one.
    void sub_140632cf0(unsigned int chapter, unsigned int old_chapter);

    int m_is_requested48;                 // set by Load
    int m_is_loaded4c;
    int m_is_choosing_done50;
    int m_is_chosen54;
    int m_choice58;                       // see Choice
    int m_is_cancelled5c;
    int m_is_hidden60;
    OsqViewParam m_param68;
    OsqSound* m_sound1390;                // not owned
    OsqArchiveUI1 m_ui1_13a0;
    OsqArchiveUI2 m_ui2_1640;
    OsqArchiveUI3 m_ui3_18f0;
    ButtonGuide* m_guide1b10;             // owned
    unsigned int m_chapter1b18;
    int m_column1b1c;
    unsigned int m_position1b20;          // position of the map
    unsigned int m_target1b24;            // position that shows the chosen chapter
    int m_shows_arrows1b28;
    int m_movement1b2c;                   // OsqArchiveMovement in the source
    int m_stage1b30;
};
static_assert(sizeof(OsqArchive) == 0x1b40, "last member and alignment of the movies");
}}}  // namespace XG::Game::Menu
