#include "Game/Corn/CTransDataBuffer.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Corn {

CTransDataBuffer::~CTransDataBuffer() {
    m_unknown08 = 0;
    m_unknown10 = 0;
    XG_SAFE_DELETE_ARRAY(m_buffer18);
    XG_SAFE_DELETE_ARRAY(m_buffer20);
}

}  // namespace Corn
}  // namespace Game
}  // namespace XG
