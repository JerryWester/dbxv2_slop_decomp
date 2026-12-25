#pragma once
// Settings of Windows that disturb a game: accessibility shortcuts, screen
// saver, mouse trails, beep, mouse speed. GUESS: all names.
#include <windows.h>

namespace XG {
namespace Afx {

class SystemSettings {
public:
    SystemSettings();

    static void Save();
    static void Restore();                // ends what Save began
    // Reads the settings again after someone changed them.
    static void Refresh() {
        s_instance.m_saved = 0;
        Save();
    }
    static void SetGameMode(int enable);  // no effect before Save

private:
    void apply() const;

    int m_saved;                 // 0x00
    int m_screen_saver;          // 0x04
    int m_mouse_trails;          // 0x08
    STICKYKEYS m_sticky_keys;    // 0x0c
    TOGGLEKEYS m_toggle_keys;    // 0x14
    FILTERKEYS m_filter_keys;    // 0x1c
    int m_beep;                  // 0x34
    int m_mouse[3];              // 0x38 two thresholds and the acceleration
    int m_mouse_speed;           // 0x44

    static SystemSettings s_instance;  // 0x1805d2e20
};

static_assert(sizeof(SystemSettings) == 0x48, "SystemSettings size");

}  // namespace Afx
}  // namespace XG
