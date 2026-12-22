#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

class EmSpriteTransform3D;

// Screen area sprites are laid out in.
struct EmSpriteScreen {
    float width;   // 0x00
    float height;  // 0x04
    float x;       // 0x08
    float y;       // 0x0c
};

// Owns the pools and the shared state of the sprite code. The slot order is
// the exported table's (0x18034f618, 19 slots, then the destructor); names are
// GUESSES, and the vfNN slots are not identified yet.
class XGCORE_API IEmSpriteSystem {
public:
    IEmSpriteSystem(const IEmSpriteSystem& other);
    static IEmSpriteSystem* Instantiate(const char* name, int line, const char* file);

    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual EmSpriteScreen GetScreen() = 0;                    // 5
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual int GetDefaultTechnique(int slot) = 0;             // 8
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual class IEmSpriteFunction* FindFunction(int id) = 0;  // 11
    virtual void vf12() = 0;
    virtual int IsTransform3DEnable() = 0;                     // 13
    virtual EmSpriteTransform3D* GetTransform3D() = 0;         // 14
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;

protected:
    IEmSpriteSystem() {}
    virtual ~IEmSpriteSystem();
};

}  // namespace Eva
}  // namespace XG
