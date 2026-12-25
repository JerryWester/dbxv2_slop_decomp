#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <vector>

namespace XG { namespace Game { namespace Menu {
class FesReceptionState;

// GUESS: name. A figure of the enemy as the detail page shows it.
struct TtlMenuQuestBattleFigure {
    unsigned char m_unknown00[0x22];
    unsigned char m_level22;
    unsigned char m_unknown23[5];
};
static_assert(sizeof(TtlMenuQuestBattleFigure) == 0x28, "stride of the vector");

// Movie of the figure battle against a stage (STORYSELE.iggy), owned by TtlMenuQuestBattle: the
// list of the stages and the detail window with its pages Com1, Story1 and Story2. The members
// are named after the movie methods they call. Partial: the functions for the pictures and
// rarity of the figures are not part of this unit. GUESS: all other names.
class TtlMenuQuestBattleUI : public OggyBaseSe {
public:
    TtlMenuQuestBattleUI();                // 0x1408c7d70
    ~TtlMenuQuestBattleUI() override;      // 0x1408c7e10, ??_G 0x1408c7eb0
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

    int IsLoaded();                        // 0x1408c7f70
    // Starts the movie again. GUESS: the meaning of value.
    void Build(long long value);           // 0x1408c7fc0
    void Create();                         // 0x1408c8150
    void DetailEnd();                      // 0x1408c8210
    void DetailIn();                       // 0x1408c8250
    int DetailIsEnded();                   // 0x1408c8290
    int DetailIsInEnded();                 // 0x1408c82a0
    int DetailIsStarted();                 // 0x1408c82b0
    void DetailSetCom1_Base(const wchar_t* first, const wchar_t* second, const wchar_t* third,
                            const wchar_t* fourth);                              // 0x1408c82c0
    void DetailSetCom1_Common(const wchar_t* first, const wchar_t* second, int number);  // 0x1408c83b0
    void DetailSetCom1_EnemyImage(const wchar_t* name);                          // 0x1408c8490
    void DetailSetCom1_EnemyName(const wchar_t* name);                           // 0x1408c84a0
    void DetailSetCom1_FigureIconLevel(const std::vector<TtlMenuQuestBattleFigure>& figures,
                                       const wchar_t* text);                     // 0x1408c8670
    void DetailSetCom1_Reward(unsigned int number, const wchar_t* first,
                              const wchar_t* second);                            // 0x1408c8870
    void DetailSetSpin(int page, int count, int number);                         // 0x1408c8950
    void DetailSetSpin(const wchar_t* text, int number);                         // 0x1408c89c0
    void DetailSetSpin();                  // 0x1408c8a70, no text
    void DetailSetStory1_Base(const wchar_t* first, const wchar_t* second,
                              const wchar_t* third);                             // 0x1408c8a80
    void DetailSetStory1_Common(const wchar_t* first, const wchar_t* second,
                                unsigned int number);                            // 0x1408c8b60
    void DetailSetStory1_EnemyImage(const wchar_t* name);                        // 0x1408c8c40
    void DetailSetStory1_EnemyName(const wchar_t* name);                         // 0x1408c8c50
    void DetailSetStory1_FigureIconLevel(const std::vector<TtlMenuQuestBattleFigure>& figures,
                                         const wchar_t* text);                   // 0x1408c8e20
    void DetailSetStory1_Outline(const wchar_t* text);                           // 0x1408c9020
    void DetailSetStory1_PageNumber(const wchar_t* text, unsigned int page,
                                    unsigned int count);                         // 0x1408c9030
    void DetailSetStory1_Reward(unsigned int number, const wchar_t* first,
                                const wchar_t* second);                          // 0x1408c9100
    void DetailSetStory2_DispEnemy(unsigned int count);                          // 0x1408c91e0
    void DetailSetStory2_EnemyImage(unsigned int enemy, const wchar_t* name);    // 0x1408c91f0
    void DetailSetStory2_EnemyName(unsigned int enemy, const wchar_t* name);     // 0x1408c9200
    void DetailSetStory2_FigureIconLevel(unsigned int enemy,
                                         const std::vector<TtlMenuQuestBattleFigure>& figures,
                                         const wchar_t* text);                   // 0x1408c93e0
    void DetailSetStory2_PageNumber(unsigned int enemy, const wchar_t* text, unsigned int page,
                                    unsigned int count);                         // 0x1408c9610
    void Load();                           // 0x1408c96f0
    void Unload();                         // 0x1408c97a0
    int ListIsEnded();                     // 0x1408c97e0
    void ListSetContent(unsigned int index, const wchar_t* text, int first, int second,
                        int flag);         // 0x1408c97f0
    void ListSetCount(unsigned int count);                   // 0x1408c98f0
    void ListSetNew(unsigned int index, int is_new);         // 0x1408c9900
    void ListSetNumber(int flag);                            // 0x1408c99b0
    void ListSetScroll(unsigned int first, unsigned int second);  // 0x1408c99c0
    void ListSetState(unsigned int index, int state);        // 0x1408c99d0
    // The numbers are the ones of the sounds of the figure menus.
    void PlaySound3();                     // 0x1408c99e0
    void PlaySound1();                     // 0x1408c99f0
    void PlaySound2();                     // 0x1408c9a00

private:
    enum { kMethodCount = 50 };

    void UnloadImpl();
    void Invoke(int method);
    void CallNumberText(int method, long long number, const wchar_t* text);  // 0x1408c8090
    // Folded with the same functions of other movies and not part of this unit.
    int Query(int method);                                       // 0x1405a9180
    void CallFlag(int method, int value);                        // 0x1405a9230
    void CallText(int method, const wchar_t* text);              // 0x1405dd890
    void CallNumber(int method, long long value);                // 0x140462610
    void CallNumbers(int method, long long first, long long second);  // 0x1405a9520

    int m_loading;                           // +0x1f0, set once the files are requested
    std::uintptr_t m_methods[kMethodCount];  // +0x1f8, movie method handles, see Create
    FesReceptionState* m_textures;           // +0x388, owned: pictures of the movie
};
static_assert(sizeof(TtlMenuQuestBattleUI) == 0x390, "end of the members");
}}}  // namespace XG::Game::Menu
