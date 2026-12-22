#pragma once
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/CmnSetting.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: names. Search conditions chosen in the two kinds of the menu. The
// values come from the option tables of SearchSetting.cpp.
struct AvatarSearchParam {
    int scope;    // row 0: 0 or 1
    int category;     // row 1
    int level;    // row 2
    int kind;     // row 3
    int unknown;  // always 2
};
struct PartySearchParam {
    int kind;     // row 0: 0 or 1
    int members;  // row 1
    int rule;     // row 2: 2 = any; selects the map list
    int map;      // row 3: entry of the rule's map id list
};

// Search condition menu used by FlowAvatarSearch and FlowPartySearch. RTTI
// names Menu::OggyBase as the only parent; own virtuals are ??_G, vf09 and vf11
// (folded with PartySetting's). GUESS: method and member names.
class SearchSetting : public OggyBase {
public:
    enum Mode { kModeAvatar = 0, kModeParty = 1 };

    explicit SearchSetting(int mode);              // 0x1405e03a0
    ~SearchSetting() override;                     // inlined in ??_G 0x1405e0490
    void vf09(float elapsed) override;             // 0x1405e0690
    void vf11(Eva::EmDrawContext* ctx) override;   // folded: PartySetting 0x14058bf20

    void Cancel();                                 // 0x1405e0520
    AvatarSearchParam GetAvatarParam();            // 0x1405e0550
    PartySearchParam GetPartyParam();              // 0x1405e05f0

private:
    // Both fill a row from one of the option groups of SearchSetting.cpp.
    static void AddOptions(int group, CmnSettingEntry* entry);  // 0x1405e08c0
    static void SetOptions(int group, CmnSettingEntry* entry);  // always inlined
    // CmnSetting link callback: a new rule replaces the options of the map row.
    static int OnSelectionChanged(std::vector<CmnSettingEntry>* entries, int row);  // 0x1405e0810
    void SetupAvatar();                            // 0x1405e0970
    void SetupParty();                             // 0x1405e0c10

    unsigned char m_unknown1d8[8];
    int m_mode;             // +0x1e0, Mode
    CmnSetting* m_setting;  // +0x1e8
    ButtonGuide* m_guide;   // +0x1f0
    unsigned char m_unknown1f8[8];
};
static_assert(sizeof(SearchSetting) == 0x200, "allocation in FlowAvatarSearch");
}}}  // namespace XG::Game::Menu
