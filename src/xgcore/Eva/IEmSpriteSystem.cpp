#include "Eva/IEmSpriteSystem.h"
#include "XG/Heap.h"

namespace XG {
namespace Eva {

extern "C" IEmSpriteSystem* sub_18007d7d0(const char* name, int line, const char* file);

IEmSpriteSystem::IEmSpriteSystem(const IEmSpriteSystem&) {}

IEmSpriteSystem::~IEmSpriteSystem() {}

IEmSpriteSystem* IEmSpriteSystem::Instantiate(const char* name, int line, const char* file) {
    return sub_18007d7d0(name, line, file);
}

}  // namespace Eva
}  // namespace XG
