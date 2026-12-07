#pragma once
// XG::DynToon::DynToonUtil: creates and releases DynToonPropertyBundles.
#include "XG/Api.h"

namespace XG {
namespace DynToon {
class DynToonPropertyBundle;

class RENDERPASS_API DynToonUtil {
public:
    // From a .dyt image: a new DynToon container drawn by a Dytc unit.
    static DynToonPropertyBundle* CreateDynTRUCFromDyt(const void* dyt, int size, int main_cluster);
    // From an .emb image: a new EmTextureContainer drawn by an Emtc unit.
    // GUESS: `simplified` picks EmtcSimplified over Emtc.
    static DynToonPropertyBundle* CreateDynTRUCFromEmb(const void* emb, int main_cluster, int simplified);
    static void ReleasePropertyBundle(DynToonPropertyBundle* bundle);
};

}  // namespace DynToon
}  // namespace XG
