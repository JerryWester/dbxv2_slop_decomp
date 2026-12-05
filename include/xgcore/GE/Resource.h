#pragma once
#include "XG/Api.h"

namespace XG {
namespace GE {

// vftable layout from xgcore exports (symbols/xgcore.classes.h).
class XGCORE_API Resource {
public:
    virtual ~Resource();
    virtual void* GetResource();                // [1]
    virtual void* GetPlatformResource();        // [2]
    virtual unsigned int QuerySize() const;     // [3]
    virtual void ReleaseResource();             // [4]

    unsigned int Release();                     // returns the count before release (GUESS)
};

class XGCORE_API VertexBuffer : public Resource {
};

}  // namespace GE
}  // namespace XG
