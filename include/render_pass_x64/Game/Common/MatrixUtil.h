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
// A view matrix at eye looking at at.
Eva::EmMatrix& MakeLookAtMatrix(Eva::EmMatrix& m, Eva::EmVector eye, Eva::EmVector at, const Eva::EmVector& up);

}  // namespace Common
}  // namespace Game
}  // namespace XG
