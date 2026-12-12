#pragma once
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/CmnSetting.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: names. Room settings handed to the menu and read back from it.
struct PartySettingParam {
    int kind;        // row 0: 0 or 1
    int rule;        // row 1: selects the map list
    int map;         // row 2: entry of the rule's map id list
    int restricted;  // row 3
};

// Room settings menu of the party lobby. RTTI names Menu::OggyBase as the only
// parent; own virtuals are ??_G, vf09 and vf11. The option rows live in an
// owned CmnSetting. GUESS: method and member names.
class PartySetting : public OggyBase {
public:
    // param is null when a new room is set up.
    explicit PartySetting(const PartySettingParam* param);  // 0x14058bd80
    ~PartySetting() override;                               // inlined in ??_G 0x14058be90
    void vf09(float elapsed) override;                      // 0x14058c000
    void vf11(Eva::EmDrawContext* ctx) override;            // 0x14058bf20, folded with SearchSetting

    PartySettingParam GetParam();                           // 0x14058bf60

private:
    enum Mode { kModeNew = 0, kModeKind0 = 1, kModeKind1 = 2, kModeNone = 3 };

    // Both fill a row from one of the option groups of PartySetting.cpp.
    static void AddOptions(int group, CmnSettingEntry* entry);  // 0x14058c1e0
    static void SetOptions(int group, CmnSettingEntry* entry);  // always inlined
    // CmnSetting link callback: a new rule replaces the options of the map row.
    static int OnSelectionChanged(std::vector<CmnSettingEntry>* entries, int row);  // 0x14058c160
    void SetupFromParam(const PartySettingParam* param);    // 0x14058c290
    void SetupNew();                                        // 0x14058c670

    unsigned char m_unknown1d8[8];
    int m_mode;              // +0x1e0
    int m_unrestricted1e4;   // +0x1e4, nonzero: row 3 offers both options
    CmnSetting* m_setting;   // +0x1e8
    ButtonGuide* m_guide;    // +0x1f0
};
}}}  // namespace XG::Game::Menu
