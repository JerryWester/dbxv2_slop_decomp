// Matrix helpers shared by GameRenderPass, Scene and the render tasks.
// GUESS: that they form one file; no other code of the DLL names them.
#include "Game/Common/MatrixUtil.h"
#include "Eva/EmMatrixMath.h"

namespace XG {
namespace Eva {

// The same inverse as EmMatrixInverse in xgcore, with the determinant expanded.
void EmMatrix::Inverse(const EmMatrix& src) {
    float det = DeterminantOf(src);
    InverseOf(this, src, det);
}

}  // namespace Eva

namespace Game {
namespace Common {

// The mirror matrix of the plane x, y, z (its normal) and w (its distance).
void ReflectMatrix(Eva::EmMatrix& out, const Eva::EmVector& plane) {
    float a = -2.0f * plane.x;
    float b = -2.0f * plane.y;
    float c = -2.0f * plane.z;
    float x = plane.x, y = plane.y, z = plane.z, w = plane.w;
    out.m[0][0] = 1.0f - 2.0f * x * x;
    out.m[0][1] = x * b;
    out.m[0][2] = x * c;
    out.m[0][3] = 0.0f;
    out.m[1][0] = y * a;
    out.m[1][1] = 1.0f - 2.0f * y * y;
    out.m[1][2] = y * c;
    out.m[1][3] = 0.0f;
    out.m[2][0] = z * a;
    out.m[2][1] = z * b;
    out.m[2][2] = 1.0f - 2.0f * z * z;
    out.m[2][3] = 0.0f;
    out.m[3][0] = w * a;
    out.m[3][1] = w * b;
    out.m[3][2] = w * c;
    out.m[3][3] = 1.0f;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
