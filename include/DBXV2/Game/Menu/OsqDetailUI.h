#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <stdexcept>  // std::wstring without <string>, see docs/matching_idioms.md

namespace XG { namespace Game {
namespace Common { class OggyLibraryBase; }
namespace Menu {
// Movie with the details of an offline story quest (OSQ_QUEST.iggy, with the parts of
// CMN_QUEST.iggy), owned by Menu::OsqDetail: a frame with tabs, the page of the quest
// (Detail1) and the page of the story (Detail2). The members are named after the movie
// methods they call.
class OsqDetailUI : public OggyBaseSe {
public:
    OsqDetailUI();                         // 0x140638970
    ~OsqDetailUI() override;               // 0x1406389f0
    void vf09(float elapsed) override;     // 0x140639b30, key icons and movie
    void vf11(Eva::EmDrawContext* ctx) override;  // 0x1406397d0, draws at the position

    void Create();                         // 0x140639120, GUESS: name
    // GUESS: the parameter names of the next functions; index counts from 0, the movie from 1.
    void Detail1SetDifficulty(const std::wstring& text, int index);  // 0x1406391e0
    void Detail1SetDifficultyLevel(int first, int second);  // 0x1406392a0
    void Detail1SetQuest(const std::wstring& first, const std::wstring& second);  // 0x1406392b0
    void Detail1SetScore(const std::wstring& text, int score, int index);  // 0x1406392e0
    void Detail1SetStory(const std::wstring& first, const std::wstring& second);  // 0x1406393f0
    void Detail2SetMainContent(unsigned int line, int is_shown, const std::wstring& text,
                               int number, const std::wstring& second, int flag);  // 0x140639420
    void Detail2SetMainImage(unsigned int line, int number, const std::wstring& name);  // 0x140639550
    void Detail2SetMainTitle(const std::wstring& text);  // 0x140639630
    // GUESS: name. The number of story lines on the page: five, folded with other constants.
    unsigned int Detail2GetSubLineCount() const;  // 0x1400898f0
    void Detail2SetSubContent(unsigned int line, int is_shown, const std::wstring& text,
                              int flag);   // 0x140639650
    void Detail2SetSubScroll(unsigned int first, unsigned int second);  // 0x140639750
    void Detail2SetSubTitle(const std::wstring& text);   // 0x140639760
    void DetailEnd(int flag);              // 0x140639780
    int DetailIsEnded();                   // 0x140639790
    int DetailIsStarted();                 // 0x1406397a0
    void DetailSetShow(unsigned int page);  // 0x1406397b0
    void DetailStart(int flag);            // 0x1406397c0
    void End(int flag);                    // 0x140639820
    int IsLoaded();                        // 0x140639830
    void Load();                           // 0x140639870
    void Unload();                         // 0x140639980
    int IsEnded();                         // 0x1406399c0
    int IsStarted();                       // 0x1406399d0
    void SetPosition(float x, float y);    // 0x1406399e0, GUESS: name
    // The rate is given in thousandths and shown in percent with one decimal.
    void SetRate(const std::wstring& text, unsigned int rate);  // 0x140639a00
    void Start(int flag);                  // 0x140639ac0
    void TabSetButtonStateL(int state);    // 0x140639ad0
    void TabSetButtonStateR(int state);    // 0x140639ae0
    void TabSetState(unsigned int index, int state);  // 0x140639af0
    void TabSetText(const std::wstring& first, const std::wstring& second);  // 0x140639b00

    void PlaySound4();                     // 0x1405ab710, folded with QuestUI::PlaySound4

private:
    enum { kMethodCount = 25 };

    void UnloadImpl();
    // Asks a movie method without arguments; 1 without a movie or result.
    int Query(int method);                 // 0x140638b30
    // GUESS: names. Call a movie method with the given arguments; nothing without a movie.
    void CallFlag(int method, int value);                                     // 0x140638be0
    void CallText(int method, const wchar_t* text);                           // 0x140638c90
    void CallTexts(int method, const wchar_t* first, const wchar_t* second);  // 0x140638d40
    void CallNumber(int method, long long value);                             // 0x140638e00
    void CallNumbers(int method, long long first, long long second);          // 0x140638eb0

    int m_loading;                           // +0x1f0, set once the files are requested
    float m_x;                               // +0x1f4, position of the movie
    float m_y;                               // +0x1f8
    std::uintptr_t m_methods[kMethodCount];  // +0x200, movie method handles, see Create
    Common::OggyLibraryBase* m_library;      // +0x2c8, owned: CMN_QUEST.iggy
    int m_keyboard_kind;                     // +0x2d0, see KeyboardLayout::UpdateIcons
};
static_assert(sizeof(OsqDetailUI) == 0x2e0, "members and alignment of the base");
}}}  // namespace XG::Game::Menu
