#include "Afx/SystemSettings.h"
#include <string.h>

namespace XG {
namespace Afx {

SystemSettings SystemSettings::s_instance;

SystemSettings::SystemSettings() : m_saved(0), m_screen_saver(0), m_mouse_trails(1), m_beep(0) {
    int speed;
    SystemParametersInfoW(SPI_GETMOUSESPEED, 0, &speed, 0);
    m_mouse_speed = speed;
    memset(&m_sticky_keys, 0, sizeof(m_sticky_keys));
    memset(&m_toggle_keys, 0, sizeof(m_toggle_keys));
    memset(&m_filter_keys, 0, sizeof(m_filter_keys));
    memset(m_mouse, 0, sizeof(m_mouse));
}

void SystemSettings::Save() {
    if (s_instance.m_saved) return;
    s_instance.m_saved = 1;
    s_instance.m_sticky_keys.cbSize = sizeof(STICKYKEYS);
    s_instance.m_toggle_keys.cbSize = sizeof(TOGGLEKEYS);
    s_instance.m_filter_keys.cbSize = sizeof(FILTERKEYS);
    SystemParametersInfoW(SPI_GETSTICKYKEYS, sizeof(STICKYKEYS), &s_instance.m_sticky_keys, 0);
    SystemParametersInfoW(SPI_GETTOGGLEKEYS, sizeof(TOGGLEKEYS), &s_instance.m_toggle_keys, 0);
    SystemParametersInfoW(SPI_GETFILTERKEYS, sizeof(FILTERKEYS), &s_instance.m_filter_keys, 0);
    SystemParametersInfoW(SPI_GETMOUSETRAILS, sizeof(int), &s_instance.m_mouse_trails, 0);
    SystemParametersInfoW(SPI_GETSCREENSAVEACTIVE, 0, &s_instance.m_screen_saver, 0);
    SystemParametersInfoW(SPI_GETBEEP, 0, &s_instance.m_beep, 0);
    SystemParametersInfoW(SPI_GETMOUSE, 0, s_instance.m_mouse, 0);
    SystemParametersInfoW(SPI_GETMOUSESPEED, 0, &s_instance.m_mouse_speed, 0);
}

__forceinline void SystemSettings::apply() const {
    SystemParametersInfoW(SPI_SETSTICKYKEYS, sizeof(STICKYKEYS), (void*)&s_instance.m_sticky_keys, 0);
    SystemParametersInfoW(SPI_SETTOGGLEKEYS, sizeof(TOGGLEKEYS), (void*)&s_instance.m_toggle_keys, 0);
    SystemParametersInfoW(SPI_SETFILTERKEYS, sizeof(FILTERKEYS), (void*)&s_instance.m_filter_keys, 0);
    SystemParametersInfoW(SPI_SETMOUSETRAILS, s_instance.m_mouse_trails, nullptr, 0);
    SystemParametersInfoW(SPI_SETSCREENSAVEACTIVE, s_instance.m_screen_saver, nullptr, 0);
    SystemParametersInfoW(SPI_SETBEEP, s_instance.m_beep, nullptr, SPIF_SENDCHANGE);
    SystemParametersInfoW(SPI_SETMOUSE, 0, (void*)s_instance.m_mouse, SPIF_SENDCHANGE);
    SystemParametersInfoW(SPI_SETMOUSESPEED, 0, (void*)(INT_PTR)s_instance.m_mouse_speed, SPIF_SENDCHANGE);
}

void SystemSettings::Restore() {
    if (!s_instance.m_saved) return;
    s_instance.m_saved = 0;
    s_instance.apply();
}

void SystemSettings::SetGameMode(int enable) {
    if (!s_instance.m_saved) return;
    if (enable) {
        // Turn off the shortcuts, unless the user has the function itself on.
        STICKYKEYS sticky = s_instance.m_sticky_keys;
        TOGGLEKEYS toggle = s_instance.m_toggle_keys;
        FILTERKEYS filter = s_instance.m_filter_keys;
        if (!(sticky.dwFlags & SKF_STICKYKEYSON)) sticky.dwFlags &= ~(SKF_HOTKEYACTIVE | SKF_CONFIRMHOTKEY);
        if (!(toggle.dwFlags & TKF_TOGGLEKEYSON)) toggle.dwFlags &= ~(TKF_HOTKEYACTIVE | TKF_CONFIRMHOTKEY);
        if (!(filter.dwFlags & FKF_FILTERKEYSON)) filter.dwFlags &= ~(FKF_HOTKEYACTIVE | FKF_CONFIRMHOTKEY);
        SystemParametersInfoW(SPI_SETSTICKYKEYS, sizeof(STICKYKEYS), &sticky, 0);
        SystemParametersInfoW(SPI_SETTOGGLEKEYS, sizeof(TOGGLEKEYS), &toggle, 0);
        SystemParametersInfoW(SPI_SETFILTERKEYS, sizeof(FILTERKEYS), &filter, 0);
        SystemParametersInfoW(SPI_SETMOUSETRAILS, 1, nullptr, 0);
        SystemParametersInfoW(SPI_SETSCREENSAVEACTIVE, 0, nullptr, 0);
        SystemParametersInfoW(SPI_SETBEEP, 0, nullptr, SPIF_SENDCHANGE);
        int mouse[3] = {s_instance.m_mouse[0], s_instance.m_mouse[1], 0};
        SystemParametersInfoW(SPI_SETMOUSE, 0, mouse, SPIF_SENDCHANGE);
        SystemParametersInfoW(SPI_SETMOUSESPEED, 0, (void*)10, SPIF_SENDCHANGE);
    } else {
        s_instance.apply();
    }
}

}  // namespace Afx
}  // namespace XG
