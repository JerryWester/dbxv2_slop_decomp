#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

class IEmSpriteNode;
class EmDrawContext;

class XGCORE_API IEmSpriteBatch {
public:
    IEmSpriteBatch(const IEmSpriteBatch& other);
    static IEmSpriteBatch* Instantiate(const char* name, int line, const char* file, void* allocator);

    // The exported vtable 0x18034f080 has 25 pure slots before the destructor
    // (slot 25); concrete batch vtable 0x18034efb0. Names are GUESSES from the
    // RoomSearchBg call sites (DBXV2 0x14067fda0, 0x1406803e0, 0x140680300).
    virtual void Uninstantiate() = 0;  // [0]
    virtual void SetNode(IEmSpriteNode* node, unsigned int index, int flags, float time) = 0;  // [1]
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void Update(unsigned int index, int flags) = 0;  // [5]
    virtual void Draw(EmDrawContext* context, unsigned int index, int flags, int mode) = 0;  // [6]
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual void vf17() = 0;
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void vf20() = 0;
    virtual void vf21() = 0;
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;

protected:
    virtual ~IEmSpriteBatch();
};

}  // namespace Eva
}  // namespace XG
