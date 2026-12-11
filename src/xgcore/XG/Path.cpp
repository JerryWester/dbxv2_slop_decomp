#define _CRT_SECURE_NO_WARNINGS
#include "XG/Path.h"

#include <string.h>
#include <wchar.h>

namespace XG {

// Same size and relocations as the target; only the drive loop's induction
// variable differs (target derives it from the advancing path pointer, this
// build keeps a separate counter). Everything after that loop is identical.
void SplitPath(const char* path, char* drive, char* dir, char* fname, char* ext) {
    if (!path) {
        return;
    }

    const char* colon = strchr(path, ':');
    if (colon) {
        while (path <= colon) {
            if (drive) {
                *drive++ = *path;
            }
            ++path;
        }
    }
    if (drive) {
        *drive = '\0';
    }

    const char* slash = strrchr(path, '\\');
    if (slash) {
        while (path <= slash) {
            if (dir) {
                *dir++ = *path;
            }
            ++path;
        }
    }
    if (dir) {
        *dir = '\0';
    }

    const char* dot = strrchr(path, '.');
    if (dot) {
        while (path < dot) {
            if (fname) {
                *fname++ = *path;
            }
            ++path;
        }
    }
    if (fname) {
        *fname = '\0';
    }

    if (dot) {
        for (char c = *++path; c; c = *++path) {
            if (ext) {
                *ext++ = c;
            }
        }
    }
    if (ext) {
        *ext = '\0';
    }
}

void AddDelimiter(char* path) {
    if (!path) {
        return;
    }
    const size_t length = strlen(path);
    if (length && path[length - 1] != '\\') {
        path[length] = '\\';
        path[length + 1] = '\0';
    }
}

void AddDelimiterW(wchar_t* path) {
    if (!path) {
        return;
    }
    const size_t length = wcslen(path);
    if (length && path[length - 1] != L'\\') {
        path[length] = L'\\';
        path[length + 1] = L'\0';
    }
}

void AppendPath(char* path, const char* tail) {
    if (!path || !tail) {
        return;
    }
    AddDelimiter(path);
    strcat(path, *tail == '\\' ? tail + 1 : tail);
}

void AppendPathW(wchar_t* path, const wchar_t* tail) {
    if (!path || !tail) {
        return;
    }
    AddDelimiterW(path);
    wcscat(path, *tail == L'\\' ? tail + 1 : tail);
}

void CanonicalizeDelimiter(char* path) {
    if (!path) {
        return;
    }
    for (char* slash = strchr(path, '/'); slash; slash = strchr(slash, '/')) {
        *slash = '\\';
    }
}

void RemoveDelimiter(char* path) {
    if (!path) {
        return;
    }
    const size_t length = strlen(path);
    if (length && path[length - 1] == '\\') {
        path[length - 1] = '\0';
    }
}

}  // namespace XG
