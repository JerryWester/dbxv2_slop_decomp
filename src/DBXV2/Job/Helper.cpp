#include "XG/Heap.h"
#include "Job/Helper.h"
#include <cstddef>

namespace XG {
namespace Job {

void Helper::Clear() {
    static_assert(offsetof(Helper, m_jobs) == 0, "Observed Helper list prefix");
    static_assert(offsetof(Helper, m_state) == 0x10, "Observed Helper state offset");
    static_assert(sizeof(m_jobs) == 0x10, "Observed SDK list footprint");
    static_assert(sizeof(Helper) == 0x18, "Observed Helper base footprint");
    static_assert(offsetof(HandlePrefix::Interface, detach) == 0x28,
                  "Observed detach interface slot");
    for (std::list<HandlePrefix*>::iterator it = m_jobs.begin(); it != m_jobs.end();) {
        (*it)->Detach();
        it = m_jobs.erase(it);
    }
}

void Helper::Remove(HandlePrefix* handle) {
    handle->Detach();
    m_jobs.remove(handle);
}

}  // namespace Job
}  // namespace XG
