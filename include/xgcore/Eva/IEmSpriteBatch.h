#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

class XGCORE_API IEmSpriteBatch {
public:
    IEmSpriteBatch(const IEmSpriteBatch& other);
    static IEmSpriteBatch* Instantiate(const char* name, int line, const char* file, void* allocator);

protected:
    virtual ~IEmSpriteBatch();
};

}  // namespace Eva
}  // namespace XG
