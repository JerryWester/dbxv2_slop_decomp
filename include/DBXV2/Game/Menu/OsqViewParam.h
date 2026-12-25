#pragma once
#include <string>
#include <vector>

namespace XG { namespace Game { namespace Menu {

// Texts and progress of the offline story quests that their screens show. RTTI gives the class
// without a parent. GUESS: all names; members whose use is not known keep their offset.
class OsqViewParam {
public:
    enum { kChapterCount = 10, kItemCount = 4 };

    struct Item {
        int m_is_done00;
        int m_value04;
        std::wstring m_text08;
        std::wstring m_text28;
    };
    struct Entry {
        int m_is_done00;
        std::wstring m_text08;
    };
    struct Chapter {
        std::wstring m_text00;
        std::wstring m_text20;
        int m_value40;
        int m_value44;
        int m_value48;
        std::wstring m_text50;
        int m_value70;
        int m_is_done74;
        Item m_items78[kItemCount];
        std::vector<Entry> m_entries198;
    };

    OsqViewParam();                                                          // 0x14063b830
    virtual ~OsqViewParam();                                                 // 0x14063bb20
    void Copy(const OsqViewParam& other);                                    // 0x14063bc90
    // Of a thousand.
    unsigned GetProgress(unsigned chapter) const;                            // 0x14063c920
    unsigned GetTotalProgress() const;                                       // 0x14063cb40
    const std::wstring& GetText208() const;                                  // 0x14063cf60
    const std::wstring& GetText228() const;                                  // 0x14063cf70
    const std::wstring& GetText1a8() const;                                  // 0x14063cf80
    const std::wstring& GetText1c8() const;                                  // 0x14063cf90
    const std::wstring& GetText1e8() const;                                  // 0x14063cfa0
    const std::wstring& GetText128(int index) const;                         // 0x14063cfb0
    const std::wstring& GetText88() const;                                   // 0x14063cfd0
    static unsigned GetItemCount(unsigned chapter);                          // 0x14063cfe0
    int GetItemValue(unsigned chapter, unsigned item) const;                 // 0x14063d050
    const std::wstring& GetItemText28(unsigned chapter, unsigned item) const;  // 0x14063d070
    const std::wstring& GetItemText08(unsigned chapter, unsigned item) const;  // 0x14063d090
    // GUESS: name. The background of the archive that belongs to a chapter; not part of the unit.
    int GetStage(unsigned chapter) const;                                    // 0x14063d160

private:
    std::wstring m_text08;
    std::wstring m_text28;
    std::wstring m_texts48[2];
    std::wstring m_text88;
    std::wstring m_texta8;
    std::wstring m_textc8;
    std::wstring m_texte8;
    std::wstring m_text108;
    std::wstring m_texts128[4];
    std::wstring m_text1a8;
    std::wstring m_text1c8;
    std::wstring m_text1e8;
    std::wstring m_text208;
    std::wstring m_text228;
    Chapter m_chapters248[kChapterCount];
};
static_assert(sizeof(OsqViewParam::Item) == 0x48, "OsqViewParam::Item");
static_assert(sizeof(OsqViewParam::Entry) == 0x28, "OsqViewParam::Entry");
static_assert(sizeof(OsqViewParam::Chapter) == 0x1b0, "OsqViewParam::Chapter");
static_assert(sizeof(OsqViewParam) == 0x1328, "OsqViewParam");
}}}  // namespace XG::Game::Menu
