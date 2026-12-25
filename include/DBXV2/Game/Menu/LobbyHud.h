#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "Eva/EmMath.h"
#include <list>
#include <vector>

namespace XG {
namespace Game {
namespace Menu {

// The HUD of the lobby: up to three entries with a text, the map with its marks, and the queue of
// commands and texts for the movie. RTTI, vtable 0x1410bde30. GUESS: all names except the class.
class LobbyHud : public OggyBaseSe {
public:
    LobbyHud();           // 0x1405766d0, uses save data; declared only
    virtual ~LobbyHud() {}  // ??_G 0x140576900, comes with the constructor

    void AddEntry(unsigned long long id, const wchar_t* text, int is_marked);  // 0x1405769a0
    void RemoveMarkedEntry();                                                  // 0x140576c00
    void RemoveEntry(unsigned long long id);                                   // 0x140576d90
    void ClearSlot19B();                                                       // 0x140576f00
    void SetUnk2F0();                                                          // 0x140576f10
    void AddArea(int area, const Eva::EmVector& position);                            // 0x140576f20
    void sub_140577110(int area, const Eva::EmVector& position);                      // declared only; GUESS: arguments
    void AddEvent(int area, int event, const Eva::EmVector& position);                // 0x140577310
    void PageLeft();                                                           // 0x1405774f0
    void PageRight();                                                          // 0x140577610
    void SetPlayer(int area, const Eva::EmVector& position, float angle);             // 0x140577730
    void OpenMap(int is_open);                                                 // 0x140577830
    void SelectEntry(unsigned long long id);                                   // 0x140577980
    void ShowEntries(int is_shown);                                            // 0x140577a00
    void SetUnk250(int value);                                                 // 0x140577a60

    virtual void vf09(float dt) override;  // 0x140577a70, declared only

private:
    struct Entry {
        unsigned long long id;
        int number;
        std::wstring text;
        int is_marked;  // removing a marked entry removes all
        int unk34;
    };
    struct Command {
        int kind;
        int number;           // -1 for none
        const wchar_t* text;  // null for none
    };
    enum { kMaxEntries = 3, kAreaCount = 8 };

    // GUESS: __forceinline. Retail has the body in 0x140576d90, which 0x1403d31d0 calls, and expanded in
    // 0x140576c00.
    __forceinline void EraseEntry(unsigned long long id);
    std::wstring MakeText(const wchar_t* text, int is_marked);  // 0x140577cb0
    int GetEventIcon(int event);                                // 0x140577ed0
    int GetAreaIndex(int area);                                 // 0x140578050
    void PushCommand(int kind, int number, const wchar_t* text) {
        Command command = {kind, number, text};
        m_commands.push_back(command);
    }
    void SendCommands(const std::vector<Command>& commands);    // 0x1405780d0
    void sub_140578190(float dt);                               // declared only
    void sub_140578660();                                       // uses save data; declared only

    std::list<Entry> m_entries;             // +0x1f0
    std::vector<Command> m_commands;        // +0x200
    std::vector<std::string> m_texts[2];    // +0x218
    int m_text_index;                       // +0x248
    int m_unk24c;
    int m_unk250;                           // +0x250
    int m_unk254[3];
    Eva::EmVector m_area_positions[kAreaCount];    // +0x260, by the index of the area less one
    int m_unk2e0;
    int m_shown_area;                       // +0x2e4
    float m_scale;                          // +0x2e8 from the world to the map
    int m_is_map_open;                      // +0x2ec
    int m_unk2f0;                           // +0x2f0
    // The size is not known; the allocation is in the lobby and was not read.
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
