#include "Eva/IEmFile.h"
#include "XG/Heap.h"

namespace XG {
namespace Eva {

IEmFileHandle::IEmFileHandle() {}

IEmFileHandle::~IEmFileHandle() {}

// NON_MATCHING: large Win32/pack-file factory (0x5a5 bytes) allocating derived handle via XG_NEW (#267).
IEmFileHandle* IEmFileHandle::Open(const char* path, Mode mode, unsigned int flags, char* out_path) {
    (void)path;
    (void)mode;
    (void)flags;
    (void)out_path;
    return nullptr;
}

}  // namespace Eva
}  // namespace XG
