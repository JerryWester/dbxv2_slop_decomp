#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <string>

namespace XG { namespace Game { namespace Menu {
struct RecordStatsData;

// Battle statistics page of the record screen, with two sub pages. RTTI names
// OggyBaseSe as the only parent. GUESS: method, member and enumerator names.
class RecordStats : public OggyBaseSe {
public:
    explicit RecordStats(const RecordStatsData* data);  // 0x1405c1020, null: the own record
    ~RecordStats() override;                            // inlined in ??_G 0x1405c1210
    void vf09(float elapsed) override;                  // 0x1405c1350
    void vf17(const OggyEventPrefix* event) override;   // 0x1405c12a0

    void sub_1405c12c0();          // closes it
    void sub_1405c12d0(int page);  // opens a sub page
    int sub_14057b640();           // folded getter of m_is_input_enabled1fc

private:
    enum { kRowCount = 12 };
    enum Page { kPageCounts = 0, kPageBattles = 1, kPageNone = 2 };

    void ClearTexts();                              // 0x1405c1410
    void SendTexts();                               // 0x1405c1660
    void SetCounts(const RecordStatsData* data);    // 0x1405c1700
    void sub_1405c1bd0(const RecordStatsData* data);  // texts of the second page
    void SetText(std::wstring& text, const wchar_t* key, int value);
    void SetText(std::wstring& text, const wchar_t* key, int first, int second);
    void SetTexts();

    RecordStatsData* m_data1f0;
    int m_page1f8;                 // Page
    int m_is_input_enabled1fc;     // the opening animation ended
    int m_is_own200;
    std::wstring m_texts208[2][kRowCount];  // left and right column
};
static_assert(sizeof(RecordStats) == 0x508, "end of the texts; RecordMain allocates 0x510");
}}}  // namespace XG::Game::Menu
