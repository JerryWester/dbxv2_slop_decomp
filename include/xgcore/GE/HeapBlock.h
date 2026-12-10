#pragma once
#include "XG/Api.h"

namespace XG {
namespace GE {

enum HeapUsage : int;
namespace detail { struct HeapBlockMetadata; }

// Partial ABI from accessors/assignments; allocation and lifetime are unreviewed.
struct XGCORE_API HeapBlock {
    HeapBlock& operator=(const HeapBlock& other) = default;
    HeapBlock& operator=(HeapBlock&& other) = default;
    unsigned __int64 GetSize() const;
    HeapUsage GetUsage() const;

    // Declaration-only exports folded with another TU's pointer getter.
    unsigned __int64 GetAddress() const;
    void* GetBuffer() const;

private:
    // Both exported getter types refer to this same offset.
    union {
        unsigned __int64 m_address;  // 0x00
        void* m_buffer;
    };
    unsigned __int64 m_unknown08;
    unsigned __int64 m_unknown10;
    unsigned __int64 m_unknown18;
    unsigned __int64 m_unknown20;
    const detail::HeapBlockMetadata* m_metadata;  // 0x28
};

}  // namespace GE
}  // namespace XG
