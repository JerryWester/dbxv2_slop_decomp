#include "GE/HeapBlock.h"

namespace XG {
namespace GE {
namespace detail {
// Only the usage field's offset is recovered, not the complete metadata type.
struct HeapBlockMetadata {
    unsigned char unknown00[8];
    HeapUsage usage;
};
}

unsigned __int64 HeapBlock::GetSize() const {
    return m_unknown10 - m_unknown08 - m_address;
}

HeapUsage HeapBlock::GetUsage() const { return m_metadata->usage; }

}  // namespace GE
}  // namespace XG
