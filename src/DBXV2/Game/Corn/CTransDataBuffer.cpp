#include "Game/Corn/CTransDataBuffer.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Corn {

CTransDataBuffer::~CTransDataBuffer() {
    m_unknown08 = 0;
    m_unknown10 = 0;
    if (m_buffer18) {
        HeapFree(m_buffer18);
        m_buffer18 = nullptr;
    }
    if (m_buffer20) {
        HeapFree(m_buffer20);
        m_buffer20 = nullptr;
    }
    m_unknown30 = 0;
    m_unknown28 = 0;
}

}  // namespace Corn
}  // namespace Game
}  // namespace XG
