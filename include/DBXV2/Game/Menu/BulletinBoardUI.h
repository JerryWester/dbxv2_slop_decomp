#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <cstdint>

namespace XG { namespace Game { namespace Menu {
// Window of the bulletin board (BULLETINBOARD.iggy) with a title and pages of
// text. RTTI names OggyBaseSe as the direct base. The names of the functions of
// the movie come from the table at 0x1414bacc0. GUESS: the other names.
class BulletinBoardUI : public OggyBaseSe {
public:
    BulletinBoardUI();            // 0x1404e2ca0
    ~BulletinBoardUI() override;  // inlined in ??_G 0x1404e2d10
    // Slots 9 and 11 are folded with other menus (0x140462c80, 0x140462950).
    void vf09(float elapsed) override {
        if (m_ui40 != nullptr) {
            OggyBase::vf09(elapsed);
        }
    }
    void vf11(Eva::EmDrawContext* context) override {
        if (m_ui40 != nullptr) {
            OggyBase::vf11(context);
        }
    }

    void Load();     // 0x1404e2e90
    int IsLoaded();  // 0x1404e2e70
    void Open();     // 0x1404e2d90, looks the functions of the movie up
    void End();      // 0x1404e2e30
    int IsStarted();      // 0x1404e3060, 1 without a movie, as the next three
    int IsEnded();        // 0x1404e2fb0
    int IsPageStarted();  // 0x1404e31c0
    int IsPageEnded();    // 0x1404e3110
    void PageShow();      // 0x1404e3270
    void PageStart();     // 0x1404e32b0
    void Start();         // folded: 0x1404da710
    void PageEnd();       // folded: 0x1404da890
    using OggyBaseSe::PlayIndexedMenuSound;  // the bulletin board plays the sound of a new page

    const wchar_t* FindText(const wchar_t* key);  // 0x1404e2f40, the key itself if there is no text
    void SetTitle(const wchar_t* text);           // 0x1404e35b0
    void SetContent(int index, const wchar_t* first, const wchar_t* second, const wchar_t* third);  // 0x1404e3390
    void SetContentNone(const wchar_t* text);     // 0x1404e32f0
    void SetPage(int page, int count, int value);  // 0x1404e3480, no page number if the count is 0

private:
    // Index of a function of the movie in the table of the names.
    enum MovieFunction {
        kSetTitle, kSetContent, kSetContentNone, kSetPage, kSetPageNone,
        kStart, kIsStarted, kEnd, kIsEnded,
        kPageShow, kPageStart, kPageIsStarted, kPageEnd, kPageIsEnded,
        kMovieFunctionCount,
    };

    inline void ReleaseMovie();
    inline void Unload();
    inline void Call(int function);

    int m_is_requested1f0;
    int m_page1f4;  // -1 without a page
    std::uintptr_t m_members1f8[kMovieFunctionCount];
};
static_assert(sizeof(BulletinBoardUI) == 0x270, "end of the function handles, aligned");
}}}  // namespace XG::Game::Menu
