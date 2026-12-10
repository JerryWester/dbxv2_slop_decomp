#include "Game/Common/Chat/LogOggy.h"
#include "XG/Heap.h"

namespace {
// Non-owning ABI view: only this vptr and the observed slot-25 call are known.
struct OggyManagerABI;
struct OggyManagerVTableABI {
    void* unreviewed_slots[25];
    void (*slot25)(OggyManagerABI* manager, void* handle);
};
struct OggyManagerABI {
    const OggyManagerVTableABI* table;
};
}

// Lazy instance accessor; concrete manager implementation is outside this TU.
extern "C" void* sub_140790710();

namespace XG {
namespace Game {
namespace Common {
namespace Chat {

LogOggy::~LogOggy() {
    if (m_handle) {
        auto* manager = static_cast<OggyManagerABI*>(sub_140790710());
        manager->table->slot25(manager, m_handle);
        m_handle = nullptr;
    }
    m_unknown10 = 0;
    m_unknown18 = 0;
    m_unknown20 = 0;
    m_unknown28 = 0;
    m_unknown30 = 0;
    m_unknown38 = 0;
    m_unknown40 = 0;
    m_unknown48 = 0;
}

}  // namespace Chat
}  // namespace Common
}  // namespace Game
}  // namespace XG
