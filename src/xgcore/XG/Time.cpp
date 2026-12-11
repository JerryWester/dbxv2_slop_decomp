#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>

#include <string.h>
#include <time.h>

#include <utility>

#include "XG/DateTime.h"
#include "XG/TimeBase.h"

namespace XG {

unsigned __int64 GetTimeBaseCount() {
    LARGE_INTEGER count;
    QueryPerformanceCounter(&count);
    return count.QuadPart;
}

unsigned __int64 GetTimeBaseFrequency() {
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);
    return frequency.QuadPart;
}

void GetTickTimeUTC(FILETIME& time) {
    GetSystemTimeAsFileTime(&time);
}

void GetTickTimeLocal(FILETIME& time) {
    FILETIME utc;
    GetSystemTimeAsFileTime(&utc);
    FileTimeToLocalFileTime(&utc, &time);
}

void UTCToLocal(FILETIME utc, FILETIME& local) {
    FileTimeToLocalFileTime(&utc, &local);
}

void LocalToUTC(FILETIME local, FILETIME& utc) {
    LocalFileTimeToFileTime(&local, &utc);
}

void ConvertTickTime(const DateTime& date, FILETIME& time) {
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

void ConvertDateTime(FILETIME time, DateTime& out) {
    SYSTEMTIME st;
    FileTimeToSystemTime(&time, &st);
    out.year = st.wYear;
    out.month = st.wMonth;
    out.day = st.wDay;
    out.hour = st.wHour;
    out.minute = st.wMinute;
    out.second = st.wSecond;
    out.millisecond = st.wMilliseconds;
}

void ConvertDateTime(unsigned __int64 time, DateTime& out) {
    const tm* local = _localtime64(reinterpret_cast<const __time64_t*>(&time));
    if (!local) {
        memset(&out, 0, sizeof(out));
        return;
    }
    out.year = static_cast<unsigned short>(local->tm_year + 1900);
    out.month = static_cast<unsigned short>(local->tm_mon + 1);
    out.day = static_cast<unsigned short>(local->tm_mday);
    out.hour = static_cast<unsigned short>(local->tm_hour);
    out.minute = static_cast<unsigned short>(local->tm_min);
    out.second = static_cast<unsigned short>(local->tm_sec);
    out.millisecond = 0;
}

// Register-allocation residual only (same size, no relocations): the target
// keeps the earlier time in rax and the later one in rcx across the swap.
unsigned __int64 AbsDiffTime(FILETIME a, FILETIME b) {
    if (*reinterpret_cast<const unsigned __int64*>(&b) > *reinterpret_cast<const unsigned __int64*>(&a)) {
        std::swap(a, b);
    }
    return (*reinterpret_cast<const unsigned __int64*>(&a) - *reinterpret_cast<const unsigned __int64*>(&b)) /
           10000000;
}

}  // namespace XG
