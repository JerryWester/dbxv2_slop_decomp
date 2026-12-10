#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

class XGCORE_API IEmSpriteSystem {
public:
    IEmSpriteSystem(const IEmSpriteSystem& other);
    static IEmSpriteSystem* Instantiate(const char* name, int line, const char* file);

protected:
    virtual ~IEmSpriteSystem();
};

}  // namespace Eva
}  // namespace XG
