#include "Eva/IEmSpriteBatch.h"
#include "XG/Heap.h"

namespace XG {
namespace Eva {

extern "C" IEmSpriteBatch* sub_180079490(const char* name, int line, const char* file, void* allocator);

IEmSpriteBatch::IEmSpriteBatch(const IEmSpriteBatch&) {}

IEmSpriteBatch::~IEmSpriteBatch() {}

IEmSpriteBatch* IEmSpriteBatch::Instantiate(const char* name, int line, const char* file, void* allocator) {
    return sub_180079490(name, line, file, allocator);
}

}  // namespace Eva
}  // namespace XG
