// XG::GE::DefaultHeap: static local/main default GE heap handles.
#include "GE/DefaultHeap.h"

namespace XG {
namespace GE {

namespace {

Heap* s_local_handle = nullptr;
Heap* s_main_handle = nullptr;

}  // namespace

ErrorCode DefaultHeap::Initialize(const CreateParam& param) {
    if (param.local_field00 && param.local_field08) {
        HeapDesc desc;
        desc.type = 0;
        desc.field08 = param.local_field00;
        desc.field10 = param.local_field08;
        s_local_handle = HeapCreate(desc);
        if (!s_local_handle) return static_cast<ErrorCode>(0xfffd0000);
    }

    if (param.main_field10 && param.main_field18) {
        HeapDesc desc;
        desc.type = 1;
        desc.field08 = param.main_field10;
        desc.field10 = param.main_field18;
        s_main_handle = HeapCreate(desc);
        if (!s_main_handle) return kErrorCode_Failed;
    }

    return kErrorCode_Success;
}

void DefaultHeap::Finalize() {
    if (s_local_handle) {
        delete s_local_handle;
        s_local_handle = nullptr;
    }
    if (s_main_handle) {
        delete s_main_handle;
        s_main_handle = nullptr;
    }
}

Heap* DefaultHeap::LocalHandle() { return s_local_handle; }

Heap* DefaultHeap::MainHandle() { return s_main_handle; }

}  // namespace GE
}  // namespace XG
