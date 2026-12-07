// XG::DynToon::DynToonUtil
#include "DynToon/DynToonUtil.h"
#include "DynToon/DynToonContainer.h"
#include "DynToon/DynToonPropertyBundle.h"
#include "DynToon/DynToonRendererInterface.h"
#include "Eva/EmTextureContainer.h"
#include "XG/Heap.h"

namespace XG {
namespace DynToon {

using Eva::EmTextureContainer;

DynToonPropertyBundle* DynToonUtil::CreateDynTRUCFromDyt(const void* dyt, int size, int main_cluster) {
    DynToonPropertyBundle* bundle = XG_NEW DynToonPropertyBundle;
    DynToonContainer* container = DynToonContainer::Instantiate(nullptr, -1, nullptr);
    SetupDynToonContainerFromDyt(container, dyt, size);
    bundle->setDynToonContainer(container);
    bundle->setDefaultDynToonRUController();
    DynToonRendererInterface* renderer = DynToonRendererInterface::GetInstancePtr();
    if (renderer) {
        renderer->PrepareToonRenderingUnit(bundle->GetDynToonRUController(), container);
        bundle->GetDynToonRUController()->SetMainCluster(main_cluster);
    }
    return bundle;
}

DynToonPropertyBundle* DynToonUtil::CreateDynTRUCFromEmb(const void* emb, int main_cluster, int simplified) {
    DynToonPropertyBundle* bundle = XG_NEW DynToonPropertyBundle;
    EmTextureContainer* container = EmTextureContainer::Instantiate(nullptr, -1, nullptr, nullptr);
    container->Create(emb, 0, 0);
    bundle->setEmTextureContainer(container);
    bundle->setDefaultDynToonRUController();
    DynToonRendererInterface* renderer = DynToonRendererInterface::GetInstancePtr();
    if (renderer) {
        renderer->PrepareToonRenderingUnit(bundle->GetDynToonRUController(), container, simplified);
        bundle->GetDynToonRUController()->SetMainCluster(main_cluster);
    }
    return bundle;
}

void DynToonUtil::ReleasePropertyBundle(DynToonPropertyBundle* bundle) {
    if (!bundle) return;
    if (bundle->GetDynToonRUController()) {
        bundle->GetDynToonRUController()->DetachTRU();
        bundle->setDynToonRUController(nullptr);
    }
    if (bundle->GetEmTextureContainer()) {
        bundle->GetEmTextureContainer()->Uninstantiate();
        bundle->setEmTextureContainer(nullptr);
    }
    if (bundle->GetDynToonContainer()) {
        delete bundle->GetDynToonContainer();
        bundle->setDynToonContainer(nullptr);
    }
    delete bundle;
}

}  // namespace DynToon
}  // namespace XG
