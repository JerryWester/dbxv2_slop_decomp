#include "XG/Heap.h"
#include "Game/Battle/HudCutinKo.h"

namespace XG { namespace Game { namespace Battle {

// GUESS: views of the battle system and of the quest system.
struct HudCutinKoBattle {
    int IsGbbMode();  // xv2p_ProtectIsGbbMode, 0x140086cb0
};
struct HudCutinKoArea {
    int Func771DD0();  // 0x140771dd0
};
struct HudCutinKoQuest {
    unsigned char m_unknown000[0x908];
    HudCutinKoArea* m_area908;
};
extern HudCutinKoBattle* g_1415681c0;
extern HudCutinKoQuest* g_1415681b8;

// Values of the movie, one block of eight per kind.
enum { kValueIsRival = 0, kValueChara = 8, kValueY = 16, kValueX = 24, kValueZ = 32, kValues = 40 };

HudCutinKo::HudCutinKo(int file_count) : Common::OggyBase(file_count, kValues), m_viewer1b0(-1) {
    vf03();
}

HudCutinKo::~HudCutinKo() {
    vf04();
}

void HudCutinKo::vf03() {
    Common::OggyBase::vf03();
    m_viewer1b0 = -1;
    for (unsigned char i = 0; i < kPlayers; ++i) {
        m_rows1b4[i].Reset();
    }
}

int HudCutinKo::IsWaiting(int index) {
    if (static_cast<unsigned int>(index) <= kPlayers - 1) return m_rows1b4[index].is_waiting;
    return 1;
}

int HudCutinKo::IsShown(int index) {
    if (static_cast<unsigned int>(index) <= kPlayers - 1) return m_rows1b4[index].is_shown;
    return 1;
}

void HudCutinKo::SetViewer(int index) {
    m_viewer1b0 = index;
}

void HudCutinKo::SetPlayer(int index, int team, float health, int chara, float x, float y, int is_hidden1,
                           int is_hidden2) {
    if (static_cast<unsigned int>(index) > kPlayers - 1) return;
    Row& row = m_rows1b4[index];
    row.last_health = row.health;
    row.health = health;
    row.team = team;
    row.chara = chara;
    row.x = x;
    row.y = y;
    row.is_hidden1 = is_hidden1;
    row.is_hidden2 = is_hidden2;
}

void HudCutinKo::SetEnabled(int index, int is_enabled) {
    m_rows1b4[index].is_enabled = is_enabled;
}

inline void HudCutinKo::SetShown(int index) {
    if (static_cast<unsigned int>(index) > kPlayers - 1) return;
    m_rows1b4[index].is_shown = 1;
    m_rows1b4[index].is_waiting = 0;
}

void HudCutinKo::vf09(float elapsed) {
    if (m_viewer1b0 < 0) return;
    int count1 = 0;
    int count2 = 0;
    for (int i = 0; i < kPlayers; ++i) {
        if (m_rows1b4[i].health > 0.0f) {
            switch (m_rows1b4[i].team) {
            case 1:
                ++count1;
                break;
            case 2:
                ++count2;
                break;
            }
        }
    }
    const int is_gbb = g_1415681c0->IsGbbMode();
    const Row& viewer = m_rows1b4[m_viewer1b0];
    for (int i = 0; i < kPlayers; ++i) {
        if (i == m_viewer1b0) continue;
        const Row& row = m_rows1b4[i];
        if (!row.is_waiting || !row.is_enabled || row.is_hidden2 || row.is_hidden1) continue;
        if (row.health > 0.0f || row.last_health <= 0.0f) continue;
        // No cut-in for the last fighter of a team.
        if (!is_gbb) {
            int count;
            switch (row.team) {
            case 1:
                count = count1;
                break;
            case 2:
                count = count2;
                break;
            default:
                continue;
            }
            if (count <= 0) continue;
        } else if (g_1415681b8 != nullptr && g_1415681b8->m_area908 != nullptr &&
                   g_1415681b8->m_area908->Func771DD0()) {
            continue;
        }
        const int x = static_cast<int>(-row.x);
        const int y = static_cast<int>(row.y);
        SetIntegerSlotValue(kValueIsRival + i, viewer.team != row.team);
        SetIntegerSlotValue(kValueChara + i, row.chara);
        SetIntegerSlotValue(kValueY + i, y);
        SetIntegerSlotValue(kValueX + i, x);
        SetIntegerSlotValue(kValueZ + i, -90);
        SetShown(i);
    }
    Common::OggyBase::vf09(elapsed);
}
}}}  // namespace XG::Game::Battle
