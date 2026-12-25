#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Game/Quest/ArchiveFlow.h"
#include <vector>

namespace XG {
namespace Eva { class EmDrawContext; }
namespace Game {
namespace Battle { class CharacterFileHandle; }
namespace Common {
// GUESS: all names. One demo that can be watched again; only its size and the
// functions that the menu of the archive calls are known here.
class CmnDemoEntry {
public:
    CmnDemoEntry();
    ~CmnDemoEntry();            // 0x1402b6670

    const void* GetSetting();   // 0x1402b71b0
    void Clear();               // 0x1402b7390

private:
    void* m_unknown00[0x1f];
};
static_assert(sizeof(CmnDemoEntry) == 0xf8, "stride in the list of the archive");

// The list of the demos. RTTI names the class. GUESS: method names.
class CmnDemoListFactory {
public:
    CmnDemoListFactory();            // 0x1402b6560
    virtual ~CmnDemoListFactory();   // 0x1402b6710

    int IsLoaded();                  // 0x1402b7260
    void Request();                  // 0x1402b7350
    void Release();                  // 0x1402b7470

private:
    void* m_unknown08[0xa];
};
static_assert(sizeof(CmnDemoListFactory) == 0x58, "end of the member of the archive");
}  // namespace Common
namespace Menu {
class ButtonGuide;
class CmnList;
class OggyBase;

// The menu of one scenario with its demos. RTTI gives Single<OsqArchiveMenu> as
// the only parent; vtable 0x1410da740. GUESS: method and member names.
class OsqArchiveMenu : public Common::Procedure::Single<OsqArchiveMenu> {
public:
    OsqArchiveMenu();           // 0x140633830: not read
    virtual ~OsqArchiveMenu();  // 0x140633a50, ??_G 0x140633d20

    void Draw(Eva::EmDrawContext* context);  // 0x140633dc0
    void Request();                          // 0x140633e20
    void Release();                          // 0x140633e80
    const void* GetDemo();                   // 0x140633fd0
    void Open();                             // 0x140635620
    void Reopen(int chapter);                // 0x140635700
    void Update(float delta);                // 0x140635790
    int IsLoaded();                          // folded: 0x140092950
    int IsFinished();                        // folded: 0x1400b9190
    int IsDecided();                         // folded: 0x1402df4a0
    int GetDemoSetting();                    // folded: 0x1402b3150

private:
    enum TextId { kTextQuestion, kTextOther };

    const wchar_t* GetCharaName(int chapter, int chara);  // 0x140633fe0
    const wchar_t* GetText(int id);                       // 0x140634070

    void StateWait();           // folded: 0x14001f580
    void StateOpen();           // 0x1406340f0
    void StateSelectChapter();  // 0x140634140: not read
    void StateLoad();           // 0x1406349f0
    void StateReopen();         // 0x140634c30: not read
    void StateSelectGroup();    // 0x140634ea0
    void StateSelectChara();    // 0x1406351f0: not read

    int m_is_loading48;
    int m_is_loaded4c;
    int m_is_finished50;
    int m_is_decided54;
    int m_is_reopened58;
    int m_chapter5c;   // -1: none
    int m_chara60;     // number of the partner, -1: none
    std::vector<int> m_values68;
    Common::CmnDemoEntry m_demo80;
    std::vector<Common::CmnDemoEntry> m_demos178;
    Common::CmnDemoListFactory m_factory190;
    CmnList* m_list1e8;
    ButtonGuide* m_guide1f0;
    OggyBase* m_menu1f8;  // the class is not known here
    Quest::ArchiveFlow m_flow200;
    Battle::CharacterFileHandle* m_messages218;
};
static_assert(sizeof(OsqArchiveMenu) == 0x220, "end of the member of Event::Archive");
}}}  // namespace XG::Game::Menu
