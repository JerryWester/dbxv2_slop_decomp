#pragma once
#include "XG/Api.h"
#include "XG/ErrorCode.h"
#include "GE/Heap.h"

namespace XG {
namespace GE {

class DefaultHeap {
public:
    struct CreateParam {
        unsigned __int64 local_size;         // 0x00
        unsigned __int64 local_max_blocks;   // 0x08
        unsigned __int64 main_size;          // 0x10
        unsigned __int64 main_max_blocks;    // 0x18
    };

    static XGCORE_API ErrorCode Initialize(const CreateParam& param);
    static XGCORE_API void Finalize();
    static XGCORE_API Heap* LocalHandle();
    static XGCORE_API Heap* MainHandle();
};

}  // namespace GE
}  // namespace XG
