#pragma once
// Matrix helpers render_pass shares between CommonSceneShadow,
// GrassActionManager and PostFxInterface. They are out of line in the DLL
// (not exported, not defined here yet). GUESS: names.
#include "Eva/EmMath.h"

namespace XG {
namespace Game {
namespace Common {

// m = m * rhs (row vectors); returns m.
Eva::EmMatrix& MultiplyMatrix(Eva::EmMatrix& m, const Eva::EmMatrix& rhs);
// A view matrix at eye looking at at (0x180046d30, defined in CommonSceneShadow.cpp).
void matrixLookAtLH(Eva::EmMatrix& out, const Eva::EmVector& eye, const Eva::EmVector& at, const Eva::EmVector& up);

// out = the inverse of m (sub_18001f520, next to GameRenderPass's code).
Eva::EmMatrix& InverseMatrix(Eva::EmMatrix& out, const Eva::EmMatrix& m);

// out = the mirror matrix of a plane: x, y, z are its normal, w its distance
// (0x180025b60, defined in MatrixUtil.cpp).
void ReflectMatrix(Eva::EmMatrix& out, const Eva::EmVector& plane);

// Defined in PortraitManager.cpp. GUESS: names.
// out = a + (b - a) * t, then rows 0 to 2 made orthonormal again.
void LerpMatrix(Eva::EmMatrix& out, const Eva::EmMatrix& a, const Eva::EmMatrix& b, float t);
// m = m * translation(t).
void TranslateMatrix(Eva::EmMatrix& m, const Eva::EmVector& t);
// out = m * rotation about x, y or z by the angle with sine s and cosine c.
void RotateMatrixX(Eva::EmMatrix& out, const Eva::EmMatrix& m, float s, float c);
void RotateMatrixY(Eva::EmMatrix& out, const Eva::EmMatrix& m, float s, float c);
void RotateMatrixZ(Eva::EmMatrix& out, const Eva::EmMatrix& m, float s, float c);

}  // namespace Common
}  // namespace Game
}  // namespace XG
