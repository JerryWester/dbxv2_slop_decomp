#pragma once
#include "Game/Menu/FesReceptionState.h"
#include "Game/Menu/OggyBaseSe.h"
#include <vector>

namespace XG { namespace Game { namespace Menu {

// A figure of a quest battle, as the setters of the levels get it.
struct TtlQuestFigure {
    unsigned char unknown00[0x22];
    unsigned char level;
    unsigned char unknown23[5];
};
static_assert(sizeof(TtlQuestFigure) == 0x28, "observed vector element stride");

// The movie of the quest battles of the figure game: a list of scenarios and
// a window with their details. Owned by TtlMenuQuestBattle. RTTI names
// OggyBaseSe as the only parent; vtable 0x1411251b8. The methods are named
// after the movie methods they call; GUESS: the remaining names and what the
// arguments mean. Six setters are not read: 0x1408c84b0 and 0x1408c8c60
// (icon images), 0x1408c8780 and 0x1408c8f30 (icon rarity), 0x1408c9210 and
// 0x1408c9500 (the same for the second story page).
class TtlMenuQuestBattleUI : public OggyBaseSe {
public:
    enum { kFigureNum = 5 };

    TtlMenuQuestBattleUI();            // 0x1408c7d70
    ~TtlMenuQuestBattleUI() override;  // 0x1408c7e10, ??_G 0x1408c7eb0

    int IsLoaded();               // 0x1408c7f70
    void Create(long long mode);  // 0x1408c7fc0
    void Create();                // 0x1408c8150, without the call of Build
    void Load();                  // 0x1408c96f0
    void Unload();                // 0x1408c97a0

    int ListIsEnded();                                                 // 0x1408c97e0
    void ListSetScroll(unsigned int value0, unsigned int value1);      // 0x1408c99c0
    void ListSetNumber(int is_shown);                                  // 0x1408c99b0
    void ListSetCount(unsigned int count);                             // 0x1408c98f0
    void ListSetState(unsigned int row, int state);                    // 0x1408c99d0
    void ListSetNew(unsigned int row, int is_new);                     // 0x1408c9900
    void ListSetContent(unsigned int row, const wchar_t* text, int value0, int value1, int flag);  // 0x1408c97f0

    // The sounds of the menu.
    void PlaySound3();  // 0x1408c99e0
    void PlaySound1();  // 0x1408c99f0
    void PlaySound2();  // 0x1408c9a00

    void DetailEnd();         // 0x1408c8210
    void DetailIn();          // 0x1408c8250
    int DetailIsEnded();      // 0x1408c8290
    int DetailIsInEnded();    // 0x1408c82a0
    int DetailIsStarted();    // 0x1408c82b0
    void DetailSetSpin(int value, int count, int is_shown);         // 0x1408c8950, "value/count"
    void DetailSetSpin(const wchar_t* text, int is_shown);          // 0x1408c89c0
    void DetailClearSpin();                                         // 0x1408c8a70

    // The page of a common scenario.
    void DetailSetCom1Base(const wchar_t* text0, const wchar_t* text1, const wchar_t* text2,
                           const wchar_t* text3);                                         // 0x1408c82c0
    void DetailSetCom1Common(const wchar_t* text0, const wchar_t* text1, int value);      // 0x1408c83b0
    void DetailSetCom1EnemyImage(const wchar_t* image);                                   // 0x1408c8490
    void DetailSetCom1EnemyName(const wchar_t* name);                                     // 0x1408c84a0
    void DetailSetCom1FigureIconLevel(const std::vector<TtlQuestFigure>& figures,
                                      const wchar_t* text);                               // 0x1408c8670
    void DetailSetCom1Reward(unsigned int value, const wchar_t* text0, const wchar_t* text1);  // 0x1408c8870

    // The pages of a story scenario.
    void DetailSetStory1Base(const wchar_t* text0, const wchar_t* text1, const wchar_t* text2);        // 0x1408c8a80
    void DetailSetStory1Common(const wchar_t* text0, const wchar_t* text1, unsigned int value);        // 0x1408c8b60
    void DetailSetStory1EnemyImage(const wchar_t* image);                                              // 0x1408c8c40
    void DetailSetStory1EnemyName(const wchar_t* name);                                                // 0x1408c8c50
    void DetailSetStory1FigureIconLevel(const std::vector<TtlQuestFigure>& figures, const wchar_t* text);  // 0x1408c8e20
    void DetailSetStory1Outline(const wchar_t* text);                                                  // 0x1408c9020
    void DetailSetStory1PageNumber(const wchar_t* text, unsigned int page, unsigned int count);        // 0x1408c9030
    void DetailSetStory1Reward(unsigned int value, const wchar_t* text0, const wchar_t* text1);        // 0x1408c9100
    void DetailSetStory2DispEnemy(unsigned int value);                                                 // 0x1408c91e0
    void DetailSetStory2EnemyImage(unsigned int enemy, const wchar_t* image);                          // 0x1408c91f0
    void DetailSetStory2EnemyName(unsigned int enemy, const wchar_t* name);                            // 0x1408c9200
    void DetailSetStory2FigureIconLevel(unsigned int enemy, const std::vector<TtlQuestFigure>& figures,
                                        const wchar_t* text);                                          // 0x1408c93e0
    void DetailSetStory2PageNumber(unsigned int enemy, const wchar_t* text, unsigned int page,
                                   unsigned int count);                                                // 0x1408c9610

private:
    enum { kMethodNum = 50 };
    // The movie methods in the order of their names at 0x1414c4270.
    enum Method {
        kMethodBuild = 0,
        kMethodListIsEnded = 5,
        kMethodListSetScroll = 6,
        kMethodListSetNumber = 7,
        kMethodListSetCount = 8,
        kMethodListSetState = 9,
        kMethodListSetNew = 10,
        kMethodListSetContent = 11,
        kMethodDetailIsStarted = 13,
        kMethodDetailEnd = 14,
        kMethodDetailIsEnded = 15,
        kMethodDetailIn = 16,
        kMethodDetailIsInEnded = 18,
        kMethodDetailSetSpin = 22,
        kMethodDetailSetCom1Base = 25,
        kMethodDetailSetCom1Common = 26,
        kMethodDetailSetCom1Reward = 27,
        kMethodDetailSetCom1EnemyImage = 28,
        kMethodDetailSetCom1EnemyName = 29,
        kMethodDetailSetCom1FigureIconLevel = 31,
        kMethodDetailSetStory1PageNumber = 33,
        kMethodDetailSetStory1Base = 34,
        kMethodDetailSetStory1Common = 35,
        kMethodDetailSetStory1Reward = 36,
        kMethodDetailSetStory1EnemyImage = 37,
        kMethodDetailSetStory1EnemyName = 38,
        kMethodDetailSetStory1FigureIconLevel = 40,
        kMethodDetailSetStory1Outline = 42,
        kMethodDetailSetStory2DispEnemy = 43,
        kMethodDetailSetStory2PageNumber = 44,
        kMethodDetailSetStory2EnemyImage = 45,
        kMethodDetailSetStory2EnemyName = 46,
        kMethodDetailSetStory2FigureIconLevel = 48,
    };

    // Calls with fixed arguments, folded with those of other movies.
    int sub_1405a9180(int method);                              // no arguments, a boolean result
    void sub_1405a9230(int method, int is_enabled);
    void sub_1405a9520(int method, long long value0, long long value1);
    void sub_1405dd890(int method, const wchar_t* text);
    void sub_140462610(int method, long long value);
    void CallNumberText(int method, long long value, const wchar_t* text);  // 0x1408c8090

    int m_is_requested1f0;
    std::uintptr_t m_methods1f8[kMethodNum];
    FesReceptionState* m_textures388;
};
static_assert(sizeof(TtlMenuQuestBattleUI) == 0x390, "end of the members");
}}}  // namespace XG::Game::Menu
