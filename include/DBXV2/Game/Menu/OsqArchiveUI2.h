#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <string>

namespace XG { namespace Game { namespace Menu {
// Quest map movie (OSQ_ARCHIVE_2.iggy) of the story quest archive, owned by
// OsqArchive. RTTI names OggyBaseSe as the direct base. The wrappers below
// forward to the movie methods they are named after; argument meanings are not
// established. GUESS: the remaining method and member names.
class OsqArchiveUI2 : public OggyBaseSe {
public:
    OsqArchiveUI2();                                // 0x140635d10
    ~OsqArchiveUI2() override;                      // 0x140635d70
    void vf09(float elapsed) override {
        if (m_ui40 != nullptr) {
            OggyBase::vf09(elapsed);
        }
    }
    void vf11(Eva::EmDrawContext* ctx) override;    // 0x140636000

    void Create();                                  // 0x140635f60
    void Load();                                    // 0x140636160
    void Unload();                                  // 0x140636200

    int IsScrolled(int a);                                              // 0x140636240
    int QuestBackIsPushed(int a);                                       // 0x140636260
    void QuestBackSetState(int a, int b);                               // 0x140636280
    void QuestSetCommonRoute(int a, int enable);                        // 0x1406362b0
    void QuestSetEndRoute(int a, int enable);                           // 0x1406362e0
    void QuestSetRoute(int a, int b, int c, const std::wstring& text);  // 0x140636310
    void QuestSetSubRoute(int a, int b, int c, int d, int e, int f, int enable);  // 0x140636350
    int QuestTitleIsPushed(int a);                                      // 0x1406363b0
    void QuestTitlePushStart(int a);                                    // 0x1406363d0
    void QuestTitleSetContent(int a, const std::wstring& text, int b, int c, int d, int e, int f,
                              int g);                                   // 0x1406363f0
    void QuestTitleSetState(int a, int b);                              // 0x140636460
    void Scroll(int a, int enable);                                     // 0x140636490
    void SetCommonLine(int a, int enable);                              // 0x1406364c0
    void SetConnectLine(int a, int b, int c);                           // 0x1406364f0
    void SetLine(int a, int b, int enable);                             // 0x140636520
    void SetSubLine(int a, int enable);                                 // 0x140636550
    void StageChangeStart(int a, int b, int enable);                    // 0x140636580
    int StageIsChanged();                                               // 0x1406365b0

    // Folded with the same functions of sibling movies; named after the method table.
    void End(int flag);                                                 // 0x140635c40
    int IsEnded();                                                      // 0x1405de1e0
    int IsLoaded();                                                     // 0x1404e2e70
    int IsStarted();                                                    // 0x1405de1f0
    void PlaySound0();                                                  // 0x1405ab700
    void PlaySound1();                                                  // 0x1405ab6e0
    void PlaySound3();                                                  // 0x1405ab6f0
    void QuestBackPushStart(int a);                                     // 0x140635950
    void Start(int flag);                                               // 0x140635cf0

private:
    enum { kMethodCount = 23 };

    void UnloadImpl();
    int CallResult(int method, const char* format, ...);  // 0x140635e50

    int m_loading;                         // +0x1f0, set once the movie files are requested
    std::uintptr_t m_methods[kMethodCount];  // +0x1f8, movie method handles, see Create
};
static_assert(sizeof(OsqArchiveUI2) == 0x2b0, "quest map layout");
}}}  // namespace XG::Game::Menu
