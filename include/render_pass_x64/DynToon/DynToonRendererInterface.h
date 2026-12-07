#pragma once
// XG::DynToon::DynToonRendererInterface (minimal: what other units call).
#include "XG/Api.h"
#include "XG/Singleton.h"

namespace XG {
namespace DynToon {
class DynToonRUController;
class DynToonContainer;
class DynToonCustomColor;
class IDynToonRenderingUnit;
}  // namespace DynToon
namespace Eva { class EmTextureContainer; }
namespace DynToon {

class RENDERPASS_API DynToonRendererInterface : public Singleton<DynToonRendererInterface> {
public:
    int PrepareToonRenderingUnit(DynToonRUController* controller, DynToonContainer* container);
    int PrepareToonRenderingUnit(DynToonRUController* controller, Eva::EmTextureContainer* container, int simplified);
    void FreeTRU(IDynToonRenderingUnit* tru);
    unsigned int AllocToonCanvas();
    void FreeToonCanvas(unsigned int canvas);
    DynToonCustomColor* AllocCustomColor();
    void FreeCustomColor(DynToonCustomColor* custom_color);
};

}  // namespace DynToon
}  // namespace XG
