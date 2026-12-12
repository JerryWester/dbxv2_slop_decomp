#pragma once
#include "XG/Api.h"

namespace XG { namespace Eva {
struct EMS_HEADER;
class EmTextureContainer;

// Call-site view of the exported sprite container interface: only slots 0 and 7
// are typed. GUESS: names of the virtuals. The protected destructor and the
// other slots still need their own review, so this is not a base class yet.
class XGCORE_API IEmSpriteContainer {
public:
    virtual void Uninstantiate() = 0;  // +0x00
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual int GetNodeCount() = 0;  // +0x38

    static IEmSpriteContainer* Instantiate(const char* name, int line, const char* file, const EMS_HEADER* data,
                                           EmTextureContainer* textures);
};
}}  // namespace XG::Eva
