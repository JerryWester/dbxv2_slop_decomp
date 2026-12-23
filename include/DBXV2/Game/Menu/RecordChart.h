#pragma once
#include "Game/Menu/OggyBase.h"
#include <cstddef>
#include <vector>

namespace XG { namespace Game {
namespace Battle { namespace Core { struct MainSystemPlayer; } }
namespace Common { class OggyLibraryBase; }
namespace Menu {

// GUESS: names. What the chart reads of a created fighter.
struct RecordChartAvatar {
    unsigned char unknown00[0xec];
    short parts0ec[4];
    short unknown0f4;
    short super_soul0f6;
    short race0f8;
    short body0fa;
    unsigned char unknown0fc[0x138 - 0xfc];
    int value138;
    unsigned char unknown13c[0x14e - 0x13c];
    unsigned short health14e;
    unsigned short ki150;
    unsigned short stamina152;
    unsigned short basic154;
    unsigned short strike156;
    unsigned short ki_blast158;
    unsigned char unknown15a[4];
    unsigned char level15e;
};
static_assert(offsetof(RecordChartAvatar, level15e) == 0x15e, "level of the fighter");

// Chart with six values (attributes) that the record and the edit screens draw into their
// own movie. RTTI names Menu::OggyBase as the parent. GUESS: method and member names.
class RecordChart : public OggyBase {
public:
    explicit RecordChart(int mode);                       // 0x1405b2430
    ~RecordChart() override;                              // inlined in ??_G 0x1405b25c0
    void vf09(float elapsed) override;                    // 0x1405b2e70
    void vf11(Eva::EmDrawContext* context) override;      // 0x1405b2930
    void vf17(const OggyEventPrefix* event) override;     // 0x1405b2670

    void sub_1405b2a10();  // closes it
    void sub_1405b2a70();  // opens it
    void SendAxis(int index);                             // 0x1405b2690
    void SelectAxis(int value);                           // 0x1405b2850
    void SendAll();                                       // 0x1405b2ad0

private:
    enum { kAxisCount = 6, kModeAnimated = 4 };
    // Values of the movie.
    enum Slot {
        kSlotMode = 0, kSlotClose = 1, kSlotSelection = 2, kSlotValues = 4, kSlotVisible = 10,
        kSlotMarks = 11, kSlotChanges = 17, kSlotCount = 23
    };

    static void DrawChart(void* player, void* payload);   // 0x1405b29b0
    void MakePlayer(const RecordChartAvatar* avatar, Battle::Core::MainSystemPlayer* player);  // 0x1405b3000
    void SendMarks();                                     // 0x1405b30e0
    void SendValues(const std::vector<short>& values);    // 0x1405b3150
    void SendChanges(const std::vector<int>& changes);    // 0x1405b31b0

    unsigned char m_unknown1d8[8];       // not set by the constructor
    int m_mode1e0;
    int m_is_ready1e4;                   // the movie has told so
    std::vector<short> m_values1e8;
    std::vector<short> m_next_values200;
    int m_marks218[kAxisCount];
    std::vector<int> m_unknown230;
    std::vector<int> m_changes248;
    Common::OggyLibraryBase* m_library260;
};
static_assert(sizeof(RecordChart) == 0x270, "RecordChart");
}}}  // namespace XG::Game::Menu
