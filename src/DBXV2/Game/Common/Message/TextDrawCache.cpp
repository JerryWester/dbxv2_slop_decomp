#include "Game/Common/Message/TextDrawCache.h"
#include "GE/Device.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {
namespace Message {

TextDrawCache::~TextDrawCache() {
    m_unknown08 = 0;
    m_unknown0c = 0;
    m_unknown10 = 0;
    m_unknown14 = 0;
    m_unknown18 = 0;
    m_unknown1c = 0;
    m_unknown20 = 0;
    if (m_buffer) {
        HeapFree(m_buffer);
        m_buffer = nullptr;
    }
    {
        GE::EngineLock lock;
        if (m_resource) {
            m_resource->Release();
            m_resource = nullptr;
        }
    }
}

}  // namespace Message
}  // namespace Common
}  // namespace Game
}  // namespace XG
