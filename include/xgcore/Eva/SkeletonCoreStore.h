#pragma once

#include "Eva/EmHandlePool.h"
#include "XG/Singleton.h"
#include <map>

namespace XG {
namespace Eva {

struct ESK_HEADER;
class SkeletonCore;

class SkeletonCoreStore : public Singleton<SkeletonCoreStore> {
private:
    friend SkeletonCore* sub_1800b0850(SkeletonCoreStore*, const ESK_HEADER*, unsigned int);
    friend void sub_1800b0970(SkeletonCoreStore*, SkeletonCore*);
    static SkeletonCore* Allocate(const ESK_HEADER* header, unsigned int key);

    EmCriticalSection m_lock{0};
    std::map<unsigned int, SkeletonCore*> m_cores;
};

#ifdef _MSC_VER
static_assert(sizeof(SkeletonCoreStore) == 0x40, "Skeleton core store size");
#endif

extern SkeletonCoreStore* dat_1805f7f10;
SkeletonCore* sub_1800b0850(SkeletonCoreStore* store, const ESK_HEADER* header, unsigned int key);
void sub_1800b0970(SkeletonCoreStore* store, SkeletonCore* core);

}  // namespace Eva

template <>
inline Eva::SkeletonCoreStore*& Singleton<Eva::SkeletonCoreStore>::Instance() {
    return Eva::dat_1805f7f10;
}

}  // namespace XG
