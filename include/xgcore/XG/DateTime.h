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

XGCORE_API void GetTickTimeLocal(_FILETIME& time);              // 0x1800d6bb0
XGCORE_API void ConvertDateTime(_FILETIME time, DateTime& out);  // 0x1800d6ca0
XGCORE_API void ConvertDateTime(unsigned __int64 time, DateTime& out);  // 0x1800d6d20

}  // namespace XG
