#pragma once
#include "XG/Api.h"

#ifndef _FILETIME_
#define _FILETIME_
typedef struct _FILETIME {
    unsigned long dwLowDateTime;
    unsigned long dwHighDateTime;
} FILETIME, *PFILETIME, *LPFILETIME;
#endif

namespace XG {

// Calendar time filled by ConvertDateTime (0x1800d6ca0) from a SYSTEMTIME:
// the day-of-week field is dropped and the last word is left untouched.
// StageTalkEvent's constructor zeroes a local as two qword stores from its
// zero register before filling it, consistent with an inline constructor.
struct DateTime {
    DateTime()
        : year(0), month(0), day(0), hour(0), minute(0), second(0), millisecond(0), reserved(0) {}

    unsigned short year;         // 0x00
    unsigned short month;        // 0x02
    unsigned short day;          // 0x04
    unsigned short hour;         // 0x06
    unsigned short minute;       // 0x08
    unsigned short second;       // 0x0a
    unsigned short millisecond;  // 0x0c
    unsigned short reserved;     // 0x0e
};

// Wall-clock helpers over the Win32 FILETIME/SYSTEMTIME APIs (XG/Time.cpp).
XGCORE_API void GetTickTimeUTC(_FILETIME& time);                // 0x1800d6ba0
XGCORE_API void GetTickTimeLocal(_FILETIME& time);              // 0x1800d6bb0
XGCORE_API void UTCToLocal(_FILETIME utc, _FILETIME& local);    // 0x1800d6be0
XGCORE_API void LocalToUTC(_FILETIME local, _FILETIME& utc);    // 0x1800d6c00
// DateTime -> FILETIME through a SYSTEMTIME whose day of week is zero.
XGCORE_API void ConvertTickTime(const DateTime& date, _FILETIME& time);  // 0x1800d6c20
XGCORE_API void ConvertDateTime(_FILETIME time, DateTime& out);  // 0x1800d6ca0
// time is a __time64_t; a failed _localtime64 clears the whole DateTime.
XGCORE_API void ConvertDateTime(unsigned __int64 time, DateTime& out);  // 0x1800d6d20
// Absolute difference of two FILETIMEs in whole seconds (100ns ticks / 1e7).
XGCORE_API unsigned __int64 AbsDiffTime(_FILETIME a, _FILETIME b);  // 0x1800d6da0

// Calendar arithmetic (XG/DateTime.cpp).
// Packs the date as the decimal number YYYYMMDDhhmmss.
XGCORE_API unsigned __int64 FormatDateTime(const DateTime& date);  // 0x1800d5670
// Splits a duration in seconds into day (capped at 0xffff) through second;
// year, month and millisecond are cleared.
XGCORE_API void GetWorkDay(DateTime& out, unsigned __int64 seconds);  // 0x1800d56b0
// Signed differences a - b; CountDay ignores the time of day.
XGCORE_API int CountDay(const DateTime& a, const DateTime& b);    // 0x1800d5770
XGCORE_API int CountMonth(const DateTime& a, const DateTime& b);  // 0x1800d5860

}  // namespace XG
