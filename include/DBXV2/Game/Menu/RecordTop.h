#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <cstdint>
#include <string>
#include <vector>

namespace XG {
namespace Eva { class EmTexture; }
namespace Game { namespace Menu {
class RecordChart;
struct RecordPlayerInfo;
struct RecordStatsData;

// GUESS: names. Name numbers of the lines on the first two sub pages.
struct RecordEquipment {
    short unknown00[6];
    short values0c[6];
    unsigned char unknown18[0x58 - 0x18];
    int value58;
};
static_assert(offsetof(RecordEquipment, value58) == 0x58, "last number");
struct RecordSkills {
    short values00[9];
};

// First page of the record screen, with three sub pages. RTTI names OggyBaseSe
// as the only parent. GUESS: method, member and enumerator names.
class RecordTop : public OggyBaseSe {
public:
    explicit RecordTop(const RecordPlayerInfo* player);  // 0x1405c4310, not written
    ~RecordTop() override;                               // inlined in ??_G 0x1405c46c0
    void vf09(float elapsed) override;                   // 0x1405c4ef0
    void vf11(Eva::EmDrawContext* context) override;     // 0x1405c4810
    void vf17(const OggyEventPrefix* event) override;    // 0x1405c47f0

    void sub_1405c4840();          // closes it
    void sub_1405c4890(int page);  // opens a sub page
    int sub_140508790();           // folded getter: nonzero when it takes input
    int sub_14057b640();           // folded getter: nonzero when it is open

private:
    enum { kMarkCount = 3, kLineCount = 8 };
    enum Page { kPageEquipment = 0, kPageSkills = 1, kPageStats = 2, kPageNone = 3 };
    // Values shown by the page, in the order of m_values200.
    enum Value {
        kValueTitle, kValueSubTitle, kValueCount, kValueFirst, kValueSecond,
        kValuePercent5, kValuePercent6, kValuePercent7, kValue8, kValueNum
    };
    // Image shown by the movie, and the one before it, which is kept until the
    // next change.
    struct Mark {
        Eva::EmTexture* texture;
        Eva::EmTexture* previous;
        int id;
    };

    void SetMark(int id, int index);                     // 0x1405c49d0
    void SetTitles(short title, short sub_title);        // 0x1405c4e20
    std::wstring sub_1405c4ff0(int kind, int id);        // name of a piece of equipment, not written
    std::wstring GetSkillName(int id);                   // 0x1405c50c0
    void SendTexts();                                    // 0x1405c5140
    void SetEquipment(const RecordEquipment* equipment);  // 0x1405c53b0
    void SetStats(const RecordStatsData* stats);         // 0x1405c5880
    void MakeStatTexts();                                // 0x1405c5a40
    void SetSkills(const RecordSkills* skills);          // 0x1405c60d0
    void AddStatText(int line, const wchar_t* key, unsigned int value);
    void AddStatText(int line, const wchar_t* key, unsigned int first, unsigned int second);
    void SendLines(const std::vector<std::wstring>& lines);

    int m_page1f0;                             // Page
    int m_is_input_enabled1f4;                 // the opening animation ended
    int m_has_marks1f8;
    int m_is_open1fc;
    std::vector<int> m_values200;              // Value
    std::wstring m_text218;
    std::wstring m_text238;
    std::vector<std::wstring> m_equipment258;
    std::vector<std::wstring> m_skills270;
    std::vector<std::wstring> m_stats288;
    RecordChart* m_chart2a0;
    Mark m_marks2a8[kMarkCount];
    std::wstring m_mark_names2f0[kMarkCount];
    std::uintptr_t m_change_mark350;           // movie function "ChangeMark"
    int m_mark_counter358;                     // makes the image names unique
    int m_value35c;
};
static_assert(sizeof(RecordTop) == 0x360, "page allocation of RecordMain");
}}}  // namespace XG::Game::Menu
