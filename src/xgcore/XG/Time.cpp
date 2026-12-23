#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>

#include <string.h>
#include <time.h>

#include "XG/DateTime.h"
#include "XG/TimeBase.h"
#include "XG/TimeImpl.h"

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

}  // namespace XG
