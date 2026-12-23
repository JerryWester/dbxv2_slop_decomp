#pragma once
#include "Game/Menu/OggyBase.h"

namespace XG { namespace Game { namespace Battle {

// Cut-in that tells that a fighter was knocked out, one row per player.
// RTTI names OggyBase as the parent. GUESS: method and member names.
class HudCutinKo : public Common::OggyBase {
public:
    enum { kPlayers = 8 };

    explicit HudCutinKo(int file_count);  // 0x1401c72a0
    ~HudCutinKo() override;               // 0x1401c74a0, ??_G 0x1401c74d0
    void vf03() override;                 // 0x1401c7560, clears the rows
    void vf09(float elapsed) override;    // 0x1401c7690

    int IsWaiting(int index);  // 0x1401c75c0, 1 until the row was shown
    int IsShown(int index);    // 0x1401c75e0
    void SetViewer(int index);  // 0x1401c7600
    // 0x1401c7610. The last health is kept to notice when it reaches zero.
    void SetPlayer(int index, int team, float health, int chara, float x, float y, int is_hidden1, int is_hidden2);
    void SetEnabled(int index, int is_enabled);  // 0x1401c7680
    void SetFile(int index, const char* path) { SetSourceCharacterFile(index, path, 1, 0); }

private:
    struct Row {
        void Reset() {
            is_enabled = 0;
            health = 0;
            last_health = 0;
            team = 0;
            chara = 0;
            x = 0;
            y = 0;
            is_shown = 0;
            is_waiting = 1;
            is_hidden1 = 0;
            is_hidden2 = 0;
        }
        int is_enabled = 0;     // +0x00
        float health = 0;       // +0x04
        float last_health = 0;  // +0x08
        int team = 0;           // +0x0c, 1 or 2
        int chara = 0;          // +0x10, a value for the movie
        float x = 0;            // +0x14
        float y = 0;            // +0x18
        int is_shown = 0;       // +0x1c
        int is_waiting = 1;     // +0x20
        int is_hidden1 = 0;     // +0x24
        int is_hidden2 = 0;     // +0x28
    };

    void SetShown(int index);

    int m_viewer1b0;  // the player who sees the HUD, -1 for none
    Row m_rows1b4[kPlayers];
};
static_assert(sizeof(HudCutinKo) == 0x318, "member of the cockpit");
}}}
