#pragma once

#include "Game/Battle/CharacterFileTable.h"

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

namespace XG { namespace Game { namespace Common {

// GUESS: all names in this header except CmnDemoListFactory.

// The texts and numbers of one setting of an event scene.
struct CmnDemoSetting {
    CmnDemoSetting() { Clear(); }

    void Clear() {
        m_text00 = "";
        m_text20 = "";
        m_value40 = -1;
        m_value44 = 0;
        m_value48 = 0;
    }

    std::string m_text00;
    std::string m_text20;
    int m_value40;
    int m_value44;
    int m_value48;
};
static_assert(sizeof(CmnDemoSetting) == 0x50, "node size of the map");

// One event scene of the list. A scene can have a setting for each of several characters.
class CmnDemoEntry {
public:
    CmnDemoEntry();                              // 0x1402b6400
    ~CmnDemoEntry();                             // 0x1402b6670
    CmnDemoEntry(const CmnDemoEntry&) = default; // 0x1402b6230

    const CmnDemoSetting* GetSetting() const;    // 0x1402b71b0
    const wchar_t* GetTitle() const;             // 0x1402b7210
    const char* GetName() const;                 // 0x1402b7230
    int HasSettings() const;                     // 0x1402b7250
    int HasSetting(int chara) const;             // 0x1402b7280
    void Clear();                                // 0x1402b7390
    void SelectChara(int chara);                 // 0x1402b7460

private:
    int m_value00;
    int m_value04;
    std::string m_name08;
    CmnDemoSetting m_setting28;  // used if there is none for the character
    // GUESS: the type. All bits are set at first, but retail copies the eight bytes as floating
    // point (two floats or a double).
    int m_values78[2];
    int m_value80;
    std::wstring m_title88;
    int m_default_chara_a8;  // negative: a scene without settings per character
    int m_chara_ac;
    std::unordered_map<int, CmnDemoSetting> m_settings_b0;
    int m_value_f0;
};
static_assert(sizeof(CmnDemoEntry) == 0xf8, "stride of the vector");

// Reads the list of the event scenes, data/system/demo_movie_list.dml. The functions that parse
// the file are not part of this unit.
class CmnDemoListFactory {
public:
    CmnDemoListFactory();                        // 0x1402b6560
    virtual ~CmnDemoListFactory();               // 0x1402b6710, ??_G 0x1402b6ac0

    int IsLoaded() const;                        // 0x1402b7260
    void Request();                              // 0x1402b7350
    void Release();                              // 0x1402b7470

private:
    // Splits "name_CODE" into the name and the code of a character. Returns whether there is one.
    int SplitCharaCode(std::string& name, std::string& code);  // 0x1402b6810

    Battle::CharacterFileTable m_files08;
    // Three callbacks of the parser. GUESS: the signatures are unknown.
    void (*m_callback28)();
    void (*m_callback30)();
    void (*m_callback38)();
    std::vector<CmnDemoEntry> m_entries40;
};
static_assert(sizeof(CmnDemoListFactory) == 0x58, "end of the members");

}}}  // namespace XG::Game::Common
