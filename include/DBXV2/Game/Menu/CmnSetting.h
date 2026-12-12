#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <vector>

namespace XG { namespace Game { namespace Menu {
// GUESS: names. One option row: label, option texts and the selected option.
// AddEntry copies the caller's record of the same layout.
struct CmnSettingEntry {
    const wchar_t* label;                  // UI slot 1 + row
    std::vector<const wchar_t*> options;   // count: slot 11 + row, text: slot 21 + row
    int selection;                         // slot 31 + row
};
static_assert(sizeof(CmnSettingEntry) == 0x28, "observed vector element stride");

// Settings list of up to ten option rows (CmnSetting menus). RTTI names
// Menu::OggyBaseSe as the only parent. Own virtuals: ??_G, vf09, vf14, vf15
// and vf17. GUESS: method and field names.
class CmnSetting : public OggyBaseSe {
public:
    // Returns a second row to refresh after a selection change, or -1.
    typedef int (*LinkCallback)(std::vector<CmnSettingEntry>* entries, int row);

    explicit CmnSetting(const char* message_file);  // 0x140660400
    ~CmnSetting() override {}                        // inlined in ??_G 0x1406605b0
    void vf09(float elapsed) override;               // 0x140660900
    void vf14(const OggyEventPrefix* event) override;  // 0x140660710
    void vf15(const OggyEventPrefix* event) override;  // 0x1406606e0
    void vf17(const OggyEventPrefix* event) override;  // 0x140660740

    void AddEntry(const CmnSettingEntry& entry);  // 0x140660610
    // Nonzero once the movie reported a choice (vf14) or cancel (vf15).
    int IsEnded();                                // 0x1406607c0
    std::vector<CmnSettingEntry>* GetEntries();   // 0x1402314b0, folded accessor
    void Refresh();                               // 0x1406607d0
    void SetLinkCallback(LinkCallback callback);  // 0x1406608f0
    void UpdateRow(int row);                      // 0x1406609c0

private:
    // No out-of-line copies exist; Refresh and UpdateRow inline these
    // bounds-checked lookups.
    const wchar_t* GetLabel(int row) {
        if (row >= 0 && static_cast<int>(m_entries1f0.size()) > row) {
            return m_entries1f0[row].label;
        }
        return nullptr;
    }
    int GetOptionCount(int row) {
        if (row >= 0 && static_cast<int>(m_entries1f0.size()) > row) {
            return static_cast<int>(m_entries1f0[row].options.size());
        }
        return 0;
    }
    const wchar_t* GetSelectedText(int row) {
        const wchar_t* text = nullptr;
        if (row >= 0 && static_cast<int>(m_entries1f0.size()) > row && m_entries1f0[row].selection >= 0) {
            text = m_entries1f0[row].options[m_entries1f0[row].selection];
        }
        return text;
    }

    std::vector<CmnSettingEntry> m_entries1f0;
    LinkCallback m_link208;
};
}}}  // namespace XG::Game::Menu
