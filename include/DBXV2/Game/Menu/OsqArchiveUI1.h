#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <string>

namespace XG { namespace Game { namespace Menu {
// Completion rate movie (OSQ_ARCHIVE_1.iggy) of the story quest archive, owned
// by OsqArchive like OsqArchiveUI2. RTTI names OggyBaseSe as the direct base.
// The wrappers below forward to the movie methods they are named after;
// argument meanings are not established. GUESS: the remaining names.
class OsqArchiveUI1 : public OggyBaseSe {
public:
    OsqArchiveUI1();                         // 0x1406357f0
    ~OsqArchiveUI1() override;               // 0x140635850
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

    void ArrowEnd(int flag);              // 0x140635930
    void ArrowPush(int a);                   // 0x140635950
    void ArrowSetShow(int a, int b, int c);  // 0x140635970
    void ArrowStart(int flag);            // 0x1406359a0
    void Create();                           // 0x140635a60
    void Load();                             // 0x140635b00
    void Unload();                           // 0x140635ba0
    void MaskEnd(int flag);               // 0x140635be0
    int MaskIsEnded();                       // 0x140635c00
    int MaskIsStarted();                     // 0x140635c10
    void MaskStart(int flag);             // 0x140635c20
    void RateEnd(int flag);               // 0x140635c40
    void RateSetDigit(int a);                // 0x140635c60
    void RateSetGauge(int a);                // 0x140635c80
    void RateSetTitle(const std::wstring& text);     // 0x140635ca0
    void RateSetValue(int a, int b, int c, int d);   // 0x140635cc0
    void RateStart(int flag);             // 0x140635cf0

    // Folded with the same functions of sibling movies; named after the method table.
    int ArrowIsEnded();                      // 0x1405ddee0
    int ArrowIsStarted();                    // 0x1405ddef0
    int IsLoaded();                          // 0x1404e2e70
    int RateIsEnded();                       // 0x1405de1e0
    int RateIsStarted();                     // 0x1405de1f0

private:
    enum { kMethodCount = 20 };

    void UnloadImpl();
    void Call(int method, const char* format, ...);  // 0x1406359c0

    int m_loading;                           // +0x1f0, set once the movie files are requested
    std::uintptr_t m_methods[kMethodCount];  // +0x1f8, movie method handles, see Create
    unsigned char m_unknown298[8];
};
static_assert(sizeof(OsqArchiveUI1) == 0x2a0, "member size in OsqArchive");
}}}  // namespace XG::Game::Menu
