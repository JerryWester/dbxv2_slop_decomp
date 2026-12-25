#include "XG/Heap.h"
#include "Game/Common/CmnDemoListFactory.h"

namespace XG { namespace Game { namespace Common {
void sub_1402b80c0();
void sub_14001fa10();  // folded, returns 1
void sub_1402b81b0();
// GUESS: std::vector::clear; not read. It destroys the entries of the list.
void sub_1402b7900(std::vector<CmnDemoEntry>* entries);
int sub_1404c1780(const char* code);  // GUESS: whether the text is the code of a character

CmnDemoEntry::CmnDemoEntry()
    : m_value00(-1), m_value04(-1), m_name08(""), m_values78{-1, -1}, m_value80(0), m_title88(L""),
      m_default_chara_a8(-1), m_chara_ac(-1), m_value_f0(0) {
    m_settings_b0.clear();
}

CmnDemoEntry::~CmnDemoEntry() {
    m_settings_b0.clear();
}

CmnDemoListFactory::CmnDemoListFactory()
    : m_files08(1), m_entries40(10) {
    m_callback28 = sub_1402b80c0;
    m_callback30 = sub_14001fa10;
    m_callback38 = sub_1402b81b0;
}

inline CmnDemoListFactory::~CmnDemoListFactory() {
    Battle::ReleaseCharacterFiles(&m_files08);
    sub_1402b7900(&m_entries40);
    std::vector<CmnDemoEntry>().swap(m_entries40);
}

int CmnDemoListFactory::SplitCharaCode(std::string& name, std::string& code) {
    size_t position = name.rfind('_');
    if (position == std::string::npos) return 0;
    code = name.substr(position);
    name = name.substr(0, position);
    if (code.size() <= 3) return 0;
    code = code.substr(1);
    return sub_1404c1780(code.c_str()) != 0;
}

const CmnDemoSetting* CmnDemoEntry::GetSetting() const {
    if (m_default_chara_a8 >= 0 && !m_settings_b0.empty() && m_chara_ac >= 0) {
        auto setting = m_settings_b0.find(m_chara_ac);
        if (m_settings_b0.end() != setting) return &setting->second;
    }
    return &m_setting28;
}

const wchar_t* CmnDemoEntry::GetTitle() const {
    return m_title88.c_str();
}

const char* CmnDemoEntry::GetName() const {
    return m_name08.c_str();
}

int CmnDemoEntry::HasSettings() const {
    if (m_default_chara_a8 < 0) return 0;
    return 1;
}

int CmnDemoListFactory::IsLoaded() const {
    return Battle::AreCharacterFilesReady(&m_files08) != 0;
}

int CmnDemoEntry::HasSetting(int chara) const {
    if (m_default_chara_a8 >= 0) {
        if (m_settings_b0.empty()) return 0;
        if (m_settings_b0.end() == m_settings_b0.find(chara)) return 0;
    }
    return 1;
}

void CmnDemoListFactory::Request() {
    Battle::SetCharacterFile(&m_files08, 0, "data/system/demo_movie_list.dml", 0, 0x80);
    Battle::RequestCharacterFiles(&m_files08);
}

void CmnDemoEntry::Clear() {
    m_value00 = -1;
    m_value04 = -1;
    m_name08 = "";
    m_setting28.Clear();
    m_values78[0] = -1;
    m_values78[1] = -1;
    m_value80 = 0;
    m_title88 = L"";
    m_default_chara_a8 = -1;
    m_chara_ac = -1;
    m_settings_b0.clear();
    m_value_f0 = 0;
}

void CmnDemoEntry::SelectChara(int chara) {
    m_chara_ac = chara;
}

void CmnDemoListFactory::Release() {
    Battle::ReleaseCharacterFiles(&m_files08);
}
}}}  // namespace XG::Game::Common

// Used by code outside of this unit: the archive menu copies the settings of an entry, and the
// parser (0x1402b81b0) adds entries to the list.
template std::unordered_map<int, XG::Game::Common::CmnDemoSetting>&
std::unordered_map<int, XG::Game::Common::CmnDemoSetting>::operator=(
    const std::unordered_map<int, XG::Game::Common::CmnDemoSetting>&);
template void std::vector<XG::Game::Common::CmnDemoEntry>::push_back(
    const XG::Game::Common::CmnDemoEntry&);
