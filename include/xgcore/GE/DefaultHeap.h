#pragma once
#include "XG/Api.h"
#include "XG/ErrorCode.h"

namespace XG {
namespace GE {

// Opaque GE heap interface; only the virtual destructor slot is used by DefaultHeap::Finalize.
class Heap {
public:
    virtual ~Heap();
};

// Descriptor passed to XG::GE::HeapCreate by DefaultHeap::Initialize.
// Default constructor matches the other GE::*Desc structs (non-POD, no /GS cookie).
struct HeapDesc {
    HeapDesc() : type(0), field08(0), field10(0) {}

    int type;                  // 0x00  0 = local, 1 = main
    unsigned __int64 field08;  // 0x08  copied from CreateParam +0x00 / +0x10
    unsigned __int64 field10;  // 0x10  copied from CreateParam +0x08 / +0x18
};

XGCORE_API Heap* HeapCreate(const HeapDesc& desc);

class DefaultHeap {
public:
    struct CreateParam {
        unsigned __int64 local_field00;  // 0x00
        unsigned __int64 local_field08;  // 0x08
        unsigned __int64 main_field10;   // 0x10
        unsigned __int64 main_field18;   // 0x18
    };

    static XGCORE_API ErrorCode Initialize(const CreateParam& param);
    static XGCORE_API void Finalize();
    static XGCORE_API Heap* LocalHandle();
    static XGCORE_API Heap* MainHandle();
};

}  // namespace GE
}  // namespace XG
