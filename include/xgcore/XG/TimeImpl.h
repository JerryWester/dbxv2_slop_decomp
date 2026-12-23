#pragma once
// Functions of XG/Time.cpp that the game expands in CountDay (0x1800d5770),
// for xgcore only. The DLL still exports them.
#include <windows.h>

#include <utility>

#include "XG/DateTime.h"

namespace XG {

inline void ConvertTickTime(const DateTime& date, FILETIME& time) {
    SYSTEMTIME st;
    st.wYear = date.year;
    st.wMonth = date.month;
    st.wDayOfWeek = 0;
    st.wDay = date.day;
    st.wHour = date.hour;
    st.wMinute = date.minute;
    st.wSecond = date.second;
    st.wMilliseconds = date.millisecond;
    SystemTimeToFileTime(&st, &time);
}

inline unsigned __int64 AbsDiffTime(FILETIME a, FILETIME b) {
    unsigned __int64 later = *reinterpret_cast<const unsigned __int64*>(&a);
    unsigned __int64 earlier = *reinterpret_cast<const unsigned __int64*>(&b);
    if (earlier > later) {
        std::swap(earlier, later);
    }
    return (later - earlier) / 10000000;
}

}  // namespace XG
