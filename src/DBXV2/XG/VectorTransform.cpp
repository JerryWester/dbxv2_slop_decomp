// The vector times matrix function that the map and IK code call.
#include "XG/VectorTransform.h"

namespace XG {

Eva::EmVector* sub_14030b230(const Eva::EmVector& input, Eva::EmVector& output, const Eva::EmMatrix& m) {
    Packed q(input);
    _mm_storeu_ps(&output.x, _mm_setr_ps(PartX(q) * m.m[0][0] + PartY(q) * m.m[1][0] + PartZ(q) * m.m[2][0] + PartW(q) * m.m[3][0],
                                          PartX(q) * m.m[0][1] + PartY(q) * m.m[1][1] + PartZ(q) * m.m[2][1] + PartW(q) * m.m[3][1],
                                          PartX(q) * m.m[0][2] + PartY(q) * m.m[1][2] + PartZ(q) * m.m[2][2] + PartW(q) * m.m[3][2],
                                          PartX(q) * m.m[0][3] + PartY(q) * m.m[1][3] + PartZ(q) * m.m[2][3] + PartW(q) * m.m[3][3]));
    return &output;
}

}  // namespace XG
