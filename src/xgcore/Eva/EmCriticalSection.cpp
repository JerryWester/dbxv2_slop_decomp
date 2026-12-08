#include "Eva/EmHandlePool.h"

namespace XG {
namespace Eva {

EmCriticalSection::EmCriticalSection() {
    InitializeCriticalSection(&m_cs);
}

}  // namespace Eva
}  // namespace XG
