#include "GE/Heap.h"

namespace XG {
namespace GE {

unsigned __int64 HeapBlock::GetSize() const {
    return m_offset - m_size - m_address;
}

HeapUsage HeapBlock::GetUsage() const { return m_heap->GetUsage(); }

}  // namespace GE
}  // namespace XG
