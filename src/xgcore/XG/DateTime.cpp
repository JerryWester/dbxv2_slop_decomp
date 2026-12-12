#include <windows.h>

#include "XG/DateTime.h"

namespace XG {

unsigned __int64 FormatDateTime(const DateTime& date) {
    unsigned __int64 value = date.year;
    value = value * 100 + date.month;
    value = value * 100 + date.day;
    value = value * 100 + date.hour;
    value = value * 100 + date.minute;
    value = value * 100 + date.second;
    return value;
}

void GetWorkDay(DateTime& out, unsigned __int64 seconds) {
    unsigned __int64 days = seconds / 86400;
    if (days > 0xffff) {
        days = 0xffff;
    }
    out.year = 0;
    out.month = 0;
    out.day = static_cast<unsigned short>(days);
    out.hour = static_cast<unsigned short>(seconds / 3600 % 24);
    out.minute = static_cast<unsigned short>(seconds / 60 % 60);
    out.second = static_cast<unsigned short>(seconds % 60);
    out.millisecond = 0;
}

// The target has ConvertTickTime and AbsDiffTime (XG/Time.cpp) inlined here by
// link-time code generation; a plain compile emits the calls.
int CountDay(const DateTime& a, const DateTime& b) {
    DateTime first = a;
    DateTime second = b;
    first.hour = first.minute = first.second = first.millisecond = 0;
    second.hour = second.minute = second.second = second.millisecond = 0;

    FILETIME first_time;
    FILETIME second_time;
    ConvertTickTime(first, first_time);
    ConvertTickTime(second, second_time);

    const int days = static_cast<int>(AbsDiffTime(first_time, second_time) / 86400);
    const unsigned __int64 first_ticks = *reinterpret_cast<const unsigned __int64*>(&first_time);
    const unsigned __int64 second_ticks = *reinterpret_cast<const unsigned __int64*>(&second_time);
    return first_ticks > second_ticks ? days : -days;
}

int CountMonth(const DateTime& a, const DateTime& b) {
    int months = a.month;
    if (a.year != b.year) {
        months += (a.year - b.year) * 12;
    }
    return months - b.month;
}

}  // namespace XG
