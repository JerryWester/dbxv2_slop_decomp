#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Game/Menu/QuestUI.h"
#include "Job/Helper.h"
#include <string>
#include <vector>

namespace XG { namespace Game { namespace Menu {
class QuestSortEntry;

// The texts of the buttons and icons. GUESS: all names; its constructor 0x140615940 is not
// read. RecordStatus has its own view of the class (RecordIconTexts).
struct IconTexts {
    ~IconTexts();  // 0x140597af0

    std::wstring m_texts000[69];
    std::wstring m_texts8a0[6];
    std::wstring m_texts960[8];
    std::wstring m_textsa60[3];
    std::wstring m_textsac0[12];
    std::wstring m_textc40;
    std::wstring m_textc60;
    std::wstring m_textc80;
    std::wstring m_textca0;
    std::wstring m_textcc0;
    std::wstring m_textce0;
};
static_assert(sizeof(IconTexts) == 0xd00, "layout");

// The menu where a quest is chosen. Class name from the RTTI; GUESS: all other names.
// Partial: what reads the save data, the unlock state, rewards, rooms or the account
// is not part of this unit.
class Quest : public Common::Procedure::Single<Quest>, public Job::Helper {
public:
    enum { KIND_NUM = 35, ICON_TEXT_NUM = 55 };

    ~Quest() override;                 // 0x140597c40
    int GetValue1ad0();                // 0x14059bff0

private:
    // Name number of a figure from a table of 34 entries by code, costume and a third number,
    // whose meaning is not known; a negative one is looked up as -1.
    int GetFigureName(int unknown, int chara, int costume, int variant);  // 0x14059b1d0, 0: not listed
    // The number and the title of the title bar for the kind of quest, -1: none.
    void GetTitle(int* value, int* title);  // 0x14059bc30
    int GetKindFlag();                 // 0x14059c000, a table by kind whose meaning is not known
    int GetOtherKindFlag();            // 0x14059c300, another one
    static int IsKind20To23(int kind);  // 0x14059c450
    void Draw(Job::HandlePrefix* job);  // 0x14059c6d0
    void StateSelect();                // 0x14059d630
    void StateListEnd();               // 0x14059dc80, not read
    void Unload();                     // 0x14059e9d0, not read

    unsigned char m_unk60[0x20];                     // +0x0060
    std::wstring m_text80;                           // +0x0080
    int m_kind_a0;                                   // +0x00a0
    int m_unka4;                                     // +0x00a4
    int m_sub_kind_a8;                               // +0x00a8
    int m_unkac;                                     // +0x00ac
    int m_is_decided_b0;                             // +0x00b0
    std::vector<QuestSortEntry*> m_listb8;           // +0x00b8 GUESS: type of the elements
    std::vector<QuestSortEntry*> m_listd0;           // +0x00d0
    std::vector<QuestSortEntry*> m_liste8;           // +0x00e8
    std::vector<int> m_lines100;                     // +0x0100 the lines of the list
    std::vector<std::vector<QuestSortEntry*>> m_groups118;  // +0x0118
    int m_cursor130;                                 // +0x0130
    unsigned char m_unk134[0x1c];                    // +0x0134
    QuestUI m_ui150;                                 // +0x0150
    unsigned char m_unk670[8];                       // +0x0670
    IconTexts m_icons678;                            // +0x0678
    std::wstring m_texts1378[ICON_TEXT_NUM];         // +0x1378
    OggyBase* m_movie1a58;                           // +0x1a58
    OggyBase* m_movie1a60;                           // +0x1a60 drawn if m_is_shown1a68 is set
    int m_is_shown1a68;                              // +0x1a68
    int m_unk1a6c;                                   // +0x1a6c
    float m_repeat_time1a70;                         // +0x1a70 since the cursor moved
    float m_repeat_wait1a74;                         // +0x1a74
    unsigned char m_unk1a78[0x28];                   // +0x1a78
    OggyBase* m_popup1aa0;                           // +0x1aa0 owned, as the next two
    void* m_unk1aa8;                                 // +0x1aa8
    OggyBase* m_popup1ab0;                           // +0x1ab0
    void* m_unk1ab8;                                 // +0x1ab8
    OggyBase* m_popup1ac0;                           // +0x1ac0
    int m_unk1ac8;                                   // +0x1ac8
    int m_is_active1acc;                             // +0x1acc the pad moves the cursor
    int m_unk1ad0;                                   // +0x1ad0
};

}}}  // namespace XG::Game::Menu
