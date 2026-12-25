#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game {
namespace Common { class OggyLibraryBase; }
namespace Menu {
// Movie of the quest menu (QUEST.iggy, with the parts of CMN_QUEST.iggy), owned by
// Menu::Quest: the date, the list of quests and the page with the details of one.
// The members are named after the movie methods they call. Partial: the
// members that reach the player's account are not part of this unit.
class QuestUI : public OggyBaseSe {
public:
    // The movie has its own set of methods for some kinds of quest.
    // GUESS: names, after the prefixes of the movie methods.
    enum Kind {
        kKindNormal,
        kKindEx,
        kKindCBF,
        kKindAllstar,
    };

    QuestUI();                             // 0x1405a8e50
    ~QuestUI() override;                   // 0x1405a8ec0
    void vf09(float elapsed) override {
        if (m_ui40 != nullptr) {
            OggyBase::vf09(elapsed);
        }
    }
    void vf11(Eva::EmDrawContext* ctx) override {
        if (m_ui40 != nullptr) {
            OggyBase::vf11(ctx);
        }
    }

    // Starts the movie again and builds the page of the kind. GUESS: the meaning of value.
    void Build(int value);                 // 0x1405a9000
    void Create(int kind, unsigned int third);  // 0x1405a95e0, GUESS: name
    void DateStart();                      // 0x1405a9780
    void DetailAllstarSetPageMode(int mode);  // 0x1405a97c0, only for kKindAllstar
    void DetailCBFSetDisableRewardMenu();  // 0x1405a97e0, only for kKindCBF
    void DetailChange(int value);          // 0x1405a9820
    void DetailEnd();                      // 0x1405a9830
    void DetailExSetPageMode(int mode);    // 0x1405a98a0, kKindEx and kKindAllstar
    int DetailIsEnded();                   // 0x1405a9a00
    int DetailIsStarted();                 // 0x1405a9a40
    void DetailSelectPage(unsigned int page);  // 0x1405a9a80
    void DetailSetPage1SuccessWhite();     // 0x1405aab20
    // Shows "first/second" and a number whose meaning is not known.
    void DetailSetSpin(int first, int second, int third);  // 0x1405ab0b0
    void DetailSetSpin();                  // 0x1405ab130, no text
    void DetailSetTitle(const wchar_t* first, const wchar_t* second);  // 0x1405ab160
    void DetailSetWindow(int flag);        // 0x1405ab1b0
    void DetailStart();                    // 0x1405ab1d0
    int IsLoaded();                        // 0x1405ab240
    void Load();                           // 0x1405ab280
    void Unload();                         // 0x1405ab390
    void ListEnd();                        // 0x1405ab3d0
    int ListIsEnded();                     // 0x1405ab430
    int ListIsStarted();                   // 0x1405ab450
    void ListSetCount(unsigned int count);  // 0x1405ab5d0
    void ListSetNew(unsigned int index, int is_new);        // 0x1405ab5f0
    void ListSetNumber(int first, int second);              // 0x1405ab610, two flags
    void ListSetScroll(unsigned int first, unsigned int second);  // 0x1405ab640
    void ListSetState(unsigned int index, int state);       // 0x1405ab660
    void ListStart();                      // 0x1405ab680
    // GUESS: names; the numbers are the ones of the menu sound table.
    void PlaySound1();                     // 0x1405ab6e0
    void PlaySound3();                     // 0x1405ab6f0
    void PlaySound0();                     // 0x1405ab700
    void PlaySound4();                     // 0x1405ab710

private:
    enum { kMethodCount = 99 };

    void UnloadImpl();
    void Invoke(int method);
    // GUESS: names. Call a movie method with the given arguments; nothing without a movie.
    void CallFlag(int method, int value);                            // 0x1405a9230
    void CallFlags(int method, int first, int second);               // 0x1405a92e0
    void CallTexts(int method, const wchar_t* first, const wchar_t* second);     // 0x1405a93a0
    void CallTextNumber(int method, const wchar_t* text, long long number);      // 0x1405a9460
    void CallNumbers(int method, long long first, long long second);             // 0x1405a9520
    // Folded with the same functions of other classes and not part of this unit.
    void CallNumber(int method, long long value);                    // 0x140462610
    void CallNumberFlag(int method, long long number, int flag);     // 0x1404626c0
    // Asks a movie method without arguments; 1 without a movie or result.
    // The sister classes OsqArchiveUI1 to 3 share this body.
    int Query(int method);                 // 0x1405a9180

    int m_loading;                           // +0x1f0, set once the files are requested
    std::uintptr_t m_methods[kMethodCount];  // +0x1f8, movie method handles, see Create
    int m_kind;                              // +0x510, a Kind
    Common::OggyLibraryBase* m_library;      // +0x518, owned: CMN_QUEST.iggy
};
static_assert(sizeof(QuestUI) == 0x520, "QuestUI members");
}}}  // namespace XG::Game::Menu
