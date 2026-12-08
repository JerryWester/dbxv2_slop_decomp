#include "Eva/CoreStores.h"
#include "Eva/ModelCoreStore.h"
#include "Eva/SkeletonCoreStore.h"

namespace XG {
namespace Eva {

ModelCoreStore::~ModelCoreStore() {}

struct CoreStores {
    CoreStores();
    ~CoreStores();

    ModelCoreStore models;
    SkeletonCoreStore skeletons;
};

static_assert(sizeof(CoreStores) == 0x80, "Eva core stores size");

__declspec(noinline) CoreStores::CoreStores() {}
__declspec(noinline) CoreStores::~CoreStores() {}

static CoreStores* s_core_stores;

EmResult Initialize() {
    if (s_core_stores)
        return static_cast<EmResult>(0);
    s_core_stores = XG_NEW_ALIGNED(16) CoreStores;
    return static_cast<EmResult>(s_core_stores ? 0 : -6);
}

void Finalize() {
    if (s_core_stores) {
        delete s_core_stores;
        s_core_stores = nullptr;
    }
}

}  // namespace Eva
}  // namespace XG
