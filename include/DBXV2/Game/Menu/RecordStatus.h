#pragma once
#include "Game/Menu/OggyBase.h"
#include <string>

namespace XG { namespace Game { namespace Menu {
struct RecordPlayerInfo;

// GUESS: names. Texts and numbers of the header, set by the constructors.
struct RecordStatusData {
    RecordStatusData() {}
    std::wstring name;         // +0x00
    std::string text20;        // +0x20
    int value40;
    int value44;
    int value48;               // negative = the movie keeps its defaults
    int value4c;
    std::wstring text50;       // +0x50
    std::wstring text70;       // +0x70
    std::wstring text90;       // +0x90, icon
    int is_shownb0;
};

// Header of the record screen (PLAYERDATA_PLF.iggy); it stays open while the
// pages change. LobbyMenu shows the same header for the player. RTTI names
// Menu::OggyBase as the only parent. GUESS: method and member names.
class RecordStatus : public OggyBase {
public:
    RecordStatus(const RecordPlayerInfo* player, int target_type);  // 0x1405c22b0
    explicit RecordStatus(const char* name);                        // 0x1405c23a0, the player's own data
    ~RecordStatus() override;                                       // inlined in ??_G 0x1405c24d0
    void vf09(float elapsed) override;                              // 0x1405c26c0

    void sub_1405c2570(int value);  // closes it
    void sub_1405c25a0();           // opens it
    void UpdateIcon();              // 0x1405c25e0

private:
    void LoadFiles();                                                        // 0x1405c2d80
    void sub_1405c2870();                                                    // reads the save
    void sub_1405c2e00(const RecordPlayerInfo* player, int target_type);     // reads the save
    void sub_1405c31b0(const char* name);                                    // reads the save
    std::wstring GetIconText(int is_button, int kind);                       // 0x1405c2b30

    unsigned char m_unknown1d8[8];
    RecordStatusData m_data1e0;
    unsigned char m_unknown298[8];
};
static_assert(sizeof(RecordStatus) == 0x2a0, "page allocation of RecordMain");
}}}
