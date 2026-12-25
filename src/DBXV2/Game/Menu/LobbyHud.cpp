#include "Game/Menu/LobbyHud.h"

#include "XG/Heap.h"

namespace std {
extern template basic_string<char>& basic_string<char>::assign(const char*, size_t);  // 0x140041b20
}

namespace XG {
namespace Game {
namespace Common {
std::wstring sub_1402e4830(int button);  // markup of a button
std::wstring EscapeMarkup(const wchar_t* text);
unsigned int FormatString(char* dst, unsigned int count, const char* format, ...);
}

namespace Menu {
static int g_entry_number;  // dat_14158c38c, 0..0xffff

enum {
    kCommandShow = 0,
    kCommandShowEntries = 1,
    kCommandHideEntries = 2,
    kCommandAdd = 3,
    kCommandRemove = 4,
    kCommandSelect = 7,
};

void LobbyHud::AddEntry(unsigned long long id, const wchar_t* text, int is_marked) {
    int count = (int)m_entries.size();
    if (count >= kMaxEntries) return;
    for (std::list<Entry>::iterator it = m_entries.begin(); it != m_entries.end(); ++it) {
        if (id == it->id) return;
    }
    Entry entry;
    entry.id = id;
    entry.number = g_entry_number;
    entry.text = MakeText(text, is_marked);
    entry.is_marked = is_marked;
    entry.unk34 = 0;
    m_entries.push_back(entry);
    int kind = count > 0 ? kCommandAdd : kCommandShow;
    PushCommand(kind, g_entry_number, m_entries.back().text.c_str());
    g_entry_number = g_entry_number + 1 > 0xffff ? 0 : g_entry_number + 1;
}

__forceinline void LobbyHud::EraseEntry(unsigned long long id) {
    if (m_entries.size() == 0) return;
    std::list<Entry>::iterator it = m_entries.begin();
    for (; it != m_entries.end(); ++it) {
        if (id == it->id) break;
    }
    if (it == m_entries.end()) return;
    PushCommand(kCommandRemove, it->number, nullptr);
    Entry& first = m_entries.front();
    if (it->is_marked) {
        PushCommand(kCommandRemove, first.number, nullptr);
        m_entries.clear();
    } else if (id == first.id) {
        m_entries.clear();
    } else {
        m_entries.erase(it);
    }
}

void LobbyHud::RemoveMarkedEntry() {
    std::list<Entry>::iterator it = m_entries.begin();
    for (; it != m_entries.end(); ++it) {
        if (it->is_marked) break;
    }
    if (it == m_entries.end()) return;
    EraseEntry(it->id);
}

void LobbyHud::RemoveEntry(unsigned long long id) {
    EraseEntry(id);
}

void LobbyHud::ClearSlot19B() {
    SetIntegerSlotValue(0x19b, 0);
}

void LobbyHud::SetUnk2F0() {
    m_unk2f0 = 1;
}

void LobbyHud::AddArea(int area, const Eva::EmVector& position) {
    int index = GetAreaIndex(area);
    if (index == -1) return;
    m_area_positions[index - 1] = position;
    int is_shown = 0;
    switch (area) {
    case 2: is_shown = 1; break;
    case 3: is_shown = 1; break;
    case 4: is_shown = 1; break;
    case 5: is_shown = 1; break;
    case 6: is_shown = 1; break;
    }
    if (is_shown) {
        if (m_texts[m_text_index].size() < m_texts[m_text_index].capacity()) {
            std::string text("BArea:");
            char buffer[0x40];
            int x = (int)(m_scale * position.x);
            int y = (int)-(m_scale * position.z);
            Common::FormatString(buffer, 0x40, "id=%d,x=%d,y=%d", index, x, y);
            text += buffer;
            m_texts[m_text_index].push_back(text);
        }
    }
}

void LobbyHud::AddEvent(int area, int event, const Eva::EmVector& position) {
    std::string text("Event:");
    Eva::EmVector place = position;
    int index = GetAreaIndex(area);
    if (index != -1) place = m_area_positions[index - 1];
    int icon = GetEventIcon(event);
    if (icon != 0 && m_texts[m_text_index].size() < m_texts[m_text_index].capacity()) {
        char buffer[0x40];
        int x = (int)(m_scale * place.x);
        int y = (int)-(m_scale * place.z);
        Common::FormatString(buffer, 0x40, "id=%d,x=%d,y=%d", icon, x, y);
        text += buffer;
        m_texts[m_text_index].push_back(text);
    }
}

void LobbyHud::PageLeft() {
    if (!m_is_map_open) return;
    if (m_texts[m_text_index].size() < m_texts[m_text_index].capacity()) {
        std::string text("PageL");
        m_texts[m_text_index].push_back(text);
    }
}

void LobbyHud::PageRight() {
    if (!m_is_map_open) return;
    if (m_texts[m_text_index].size() < m_texts[m_text_index].capacity()) {
        std::string text("PageR");
        m_texts[m_text_index].push_back(text);
    }
}

void LobbyHud::SetPlayer(int area, const Eva::EmVector& position, float angle) {
    if (!m_is_map_open) return;
    Eva::EmVector place = position;
    int index = GetAreaIndex(area);
    if (index != -1) place = m_area_positions[index - 1];
    int shown_area = area - 1;
    if (m_shown_area != shown_area) {
        m_shown_area = shown_area;
        SetIntegerSlotValue(0x1c1, shown_area);
    }
    int x = (int)(m_scale * place.x);
    int y = (int)-(m_scale * place.z);
    int degrees = (int)(angle * 57.295776f);
    if (degrees < -180) degrees += 360;
    if (degrees > 180) degrees -= 360;
    SetIntegerSlotValue(0x1be, x);
    SetIntegerSlotValue(0x1bf, y);
    SetIntegerSlotValue(0x1c0, degrees);
}

void LobbyHud::OpenMap(int is_open) {
    if (is_open) {
        m_is_map_open = 1;
    } else if (!m_is_map_open) {
        return;
    }
    if (m_texts[m_text_index].size() < m_texts[m_text_index].capacity()) {
        std::string text;
        if (is_open) {
            text = "Start";
        } else {
            text = "End";
        }
        m_texts[m_text_index].push_back(text);
    }
}

void LobbyHud::SelectEntry(unsigned long long id) {
    std::list<Entry>::iterator it = m_entries.begin();
    for (; it != m_entries.end(); ++it) {
        if (it->id == id) break;
    }
    if (it == m_entries.end()) return;
    PushCommand(kCommandSelect, it->number, nullptr);
}

void LobbyHud::ShowEntries(int is_shown) {
    PushCommand(is_shown ? kCommandShowEntries : kCommandHideEntries, -1, nullptr);
}

void LobbyHud::SetUnk250(int value) {
    m_unk250 = value;
}

std::wstring LobbyHud::MakeText(const wchar_t* text, int is_marked) {
    std::wstring result;
    if (is_marked) {
        result = Common::sub_1402e4830(0);
    } else {
        result = Common::sub_1402e4830(1);
    }
    result += Common::EscapeMarkup(text);
    return result;
}

int LobbyHud::GetEventIcon(int event) {
    switch (event) {
    case 2: return 1;
    case 3: return 15;
    case 4: return 2;
    case 5: return 3;
    case 6: return 4;
    case 7: return 5;
    case 8: return 6;
    case 9: return 7;
    case 10: return 12;
    case 11: return 13;
    case 12: return 14;
    case 17: return 12;
    case 18: return 13;
    case 19: return 14;
    case 15: return 11;
    case 14: return 16;
    case 13: return 17;
    case 16: return 8;
    case 100: return 9;
    case 101: return 10;
    case 36: return 18;
    case 38: return 19;
    case 37: return 20;
    case 39: return 21;
    case 40: return 22;
    }
    return 0;
}

int LobbyHud::GetAreaIndex(int area) {
    switch (area) {
    case 2: return 3;
    case 3: return 2;
    case 4: return 1;
    case 5: return 5;
    case 6: return 4;
    case 7: return 1;
    case 8: return 5;
    case 9: return 4;
    case 10: return 6;
    case 11: return 7;
    case 12: return 8;
    }
    return -1;
}

void LobbyHud::SendCommands(const std::vector<Command>& commands) {
    int count = (int)commands.size();
    for (int i = 0; i < count; ++i) {
        SetIntegerSlotValue(i + 2, commands[i].kind);
        if (commands[i].number >= 0) SetIntegerSlotValue(i + 10, commands[i].number);
        if (commands[i].text != nullptr) SetWideStringSlotValue(i + 18, commands[i].text);
    }
    SetIntegerSlotValue(1, count);
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
