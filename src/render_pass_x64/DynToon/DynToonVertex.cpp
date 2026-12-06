// Vertex sizes of the DynToon triangle strips. GUESS: file name; these sit
// right after DynToonCluster but its code treats them as opaque calls.
#include "DynToon/DynToonCluster.h"

namespace XG {
namespace DynToon {

void GetDegeneratedVertexDataSize(unsigned int* size, unsigned int* count) {
    if (size) *size = 2 * sizeof(Eva::EmDUtilVertexPCU0);
    if (count) *count = 4;
}

unsigned int GetVertexSize() { return sizeof(Eva::EmDUtilVertexPCU0); }

}  // namespace DynToon
}  // namespace XG
