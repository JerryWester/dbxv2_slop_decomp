#include "XG/Heap.h"
#include "XG/IkCharacter.h"
#include <cstring>

namespace XG {

IkCharacter::IkCharacter() {
    m_skeleton = nullptr;
    m_max_offset = 1.0f;
    std::memset(m_bones, 0, sizeof(m_bones));
}

float IkCharacter::vf01(void* context, const Eva::EmMatrix& matrix,
                        unsigned int mode, unsigned int mask, float elapsed) {
    mask |= mask >> 16;
    float offset = vf04(context, matrix, mode, mask);
    Eva::EmMatrix adjusted = matrix;
    adjusted.m[3][1] += offset;
    vf02(context, adjusted, mode, mask, -1.0f);
    vf03(adjusted, elapsed);
    return offset;
}

}  // namespace XG
