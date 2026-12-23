#pragma once
#include <string>
#include <vector>
#include "Game/Common/Procedure/Single.h"
#include "Game/Menu/FesReceptionState.h"
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game {
namespace Battle { struct CharacterFileHandle; }
namespace Menu {
class ButtonGuide;
class CmnDialog;
class CSZenyWindow;
struct LoginBonusTextState;

// GUESS: name. A character that is heard in a broadcast.
struct RadioVoice {
    int chara;    // GUESS: character of the icon
    int variant;  // GUESS

    bool operator<(const RadioVoice& other) const {
        if (chara == other.chara) return variant < other.variant;
        return chara < other.chara;
    }
    bool operator==(const RadioVoice& other) const { return chara == other.chara && variant == other.variant; }
};

// GUESS: name. A broadcast in the list.
struct RadioEntry {
    int m_isNew00;     // GUESS: cleared once the details are shown
    int m_unknown04;   // slot of the list next to the title
    int m_number08;    // shown in the list
    std::vector<RadioVoice> m_voices10;
    std::wstring m_title28;
    std::wstring m_outline48;
    int m_unknown68;
    int m_unknown6c;
    std::vector<int> m_icons70;  // the voices as indices of the icons of the movie
};
static_assert(sizeof(RadioEntry) == 0x88, "vector stride");

// The screen of the radio menu (RADIO_MENU.iggy). GUESS: method and member names.
class RadioUI : public OggyBaseSe {
public:
    explicit RadioUI(std::vector<RadioEntry> entries);  // 0x1405ad6d0
    ~RadioUI() override;                                // ??_G 0x1405ada60
    void vf09(float elapsed) override;                  // 0x1405adea0: uses the save data, unread
    void vf11(Eva::EmDrawContext* context) override;    // 0x1405ade20
    void vf13(const OggyEventPrefix* event) override;   // folded: 0x1404c3ac0
    void vf14(const OggyEventPrefix* event) override;   // 0x1405adc30: asks before a broadcast is bought, not written
    void vf17(const OggyEventPrefix* event) override;   // 0x1405ade00

    std::vector<RadioEntry> GetEntries() const;         // 0x1405ade70

private:
    enum { LIST_ROWS = 10, DETAIL_ICONS = 6, TEXT_NUM = 128 };
    int FindVoice(int chara, int variant) const;        // expanded in the constructor
    void OnShow(int kind, int index);                   // 0x1405ae3c0

    std::vector<RadioEntry> m_entries1f0;
    std::vector<RadioVoice> m_voices208;    // of all entries, sorted, each once
    int m_index220;                         // GUESS: the selected entry
    int m_unknown224;                       // -1 at first
    std::wstring m_texts228[TEXT_NUM];
    FesReceptionState m_textures1228;
    CmnDialog* m_dialog12c8;
    int m_unknown12d0;
    LoginBonusTextState* m_itemTexts12d8;
};

// Menu with the broadcasts of the radio. RTTI names OggyBaseSe and Single<Radio>
// (+0x1f0) as the parents. GUESS: method and member names.
class Radio : public OggyBaseSe, public Common::Procedure::Single<Radio> {
public:
    Radio();                                          // 0x1405abb70
    ~Radio() override;                                // ??_G 0x1405abea0
    void vf09(float elapsed) override;                // 0x1405accb0
    void vf11(Eva::EmDrawContext* context) override;  // 0x1405abfd0

private:
    void StateOpen();    // 0x1405ac570: uses the save data, unread
    void StateLoad();    // 0x1405acab0
    void StateStart();   // 0x1405acc10
    void StateShow();    // 0x1405acb50
    void StateSelect();  // 0x1405ac040: uses the save data, unread

    Battle::CharacterFileHandle* m_file238;
    RadioUI* m_ui240;
    CSZenyWindow* m_money248;  // GUESS: type; StateOpen creates one
    ButtonGuide* m_guide250;
    OggyBase* m_window258;     // only drawn, updated and deleted here
    std::vector<RadioEntry> m_entries260;
    int m_unknown278;          // -1 at first
    int m_unknown27c;
};
static_assert(sizeof(Radio) == 0x280, "end of the members");
} } }
