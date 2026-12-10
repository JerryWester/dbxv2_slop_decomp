#pragma once
#include "Eva/EmMath.h"
#include <vector>

namespace XG {
namespace Eva { class Skeleton; }
class IkBone;

// GUESS: names and the opaque context type. RTTI identifies this as a root
// class with five virtual slots. The required prefix is observed through +0xaf;
// the complete object extent and the auxiliary element type remain unreviewed.
class IkCharacter {
public:
    IkCharacter();
    virtual ~IkCharacter();
    virtual float vf01(void* context, const Eva::EmMatrix& matrix,
                       unsigned int mode, unsigned int mask, float elapsed);
    virtual void vf02(void* context, const Eva::EmMatrix& matrix,
                      unsigned int mode, unsigned int mask, float elapsed);
    virtual void vf03(const Eva::EmMatrix& matrix, float elapsed);
    virtual float vf04(void* context, const Eva::EmMatrix& matrix,
                       unsigned int mode, unsigned int mask);

private:
    Eva::Skeleton* m_skeleton;          // +0x08
    float m_max_offset;                // +0x10, initialized to 1.0
    IkBone* m_bones[16];               // +0x18, owned; deletion not recovered
    // Storage shape only: element layout/lifetime and its cleanup helper have
    // not been recovered. No auxiliary ownership implementation is supplied.
    std::vector<void*> m_auxiliary;    // +0x98
};
}  // namespace XG
