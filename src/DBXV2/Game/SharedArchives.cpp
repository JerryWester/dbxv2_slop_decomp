#include <string.h>
#include "Game/SharedArchives.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {

// The archives and their sizes. The sizes are only written here.
extern void* g_141582dd0;
extern unsigned int g_141582dd8;
extern unsigned int g_141582ddc;
extern void* g_141582de0;
extern void* g_141582de8;
extern unsigned int g_141582df0;

void sub_1402cf590() {
    if (g_141582dd0 != nullptr) {
        HeapFree(g_141582dd0);
        g_141582dd0 = nullptr;
    }
    g_141582dd8 = 0;
    if (g_141582de0 != nullptr) {
        HeapFree(g_141582de0);
        g_141582de0 = nullptr;
    }
    g_141582ddc = 0;
}

const Eva::EMB_HEADER* sub_1402cf5e0() {
    return static_cast<const Eva::EMB_HEADER*>(g_141582de8);
}

const Eva::EMB_HEADER* sub_1402cf5f0() {
    return static_cast<const Eva::EMB_HEADER*>(g_141582dd0);
}

const Eva::EMB_HEADER* sub_1402cf600() {
    return static_cast<const Eva::EMB_HEADER*>(g_141582de0);
}

void sub_1402cf610(const void* data, unsigned int size) {
    if (g_141582de8 != nullptr) {
        HeapFree(g_141582de8);
        g_141582de8 = nullptr;
    }
    g_141582df0 = 0;
    if (data != nullptr) {
        g_141582de8 = HeapAlloc(nullptr, -1, nullptr, size, 16);
        memcpy(g_141582de8, data, size);
        g_141582df0 = size;
    }
}

void sub_1402cf690(const void* data, unsigned int size) {
    if (g_141582dd0 != nullptr) {
        HeapFree(g_141582dd0);
        g_141582dd0 = nullptr;
    }
    g_141582dd8 = 0;
    if (data != nullptr) {
        g_141582dd0 = HeapAlloc(nullptr, -1, nullptr, size, 16);
        memcpy(g_141582dd0, data, size);
        g_141582dd8 = size;
    }
}

void sub_1402cf710(const void* data, unsigned int size) {
    if (g_141582de0 != nullptr) {
        HeapFree(g_141582de0);
        g_141582de0 = nullptr;
    }
    g_141582ddc = 0;
    if (data != nullptr) {
        g_141582de0 = HeapAlloc(nullptr, -1, nullptr, size, 16);
        memcpy(g_141582de0, data, size);
        g_141582ddc = size;
    }
}

}  // namespace Game
}  // namespace XG
