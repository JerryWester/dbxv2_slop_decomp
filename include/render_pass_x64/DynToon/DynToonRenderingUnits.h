#pragma once
// The concrete toon rendering units. Emtc and EmtcSimplified: partial layouts: only the source
// container each attachTRU* call stores is known so far. RENDERPASS_API is
// left off until the classes are complete (dllexport would emit their
// implicit members here).
#include "DynToon/DynToonRUController.h"
#include "DynToon/DynToonRenderingUnitDytc.h"

namespace XG {
namespace DynToon {

class DynToonRenderingUnitEmtc : public IDynToonRenderingUnit, public TRUColorCustomizer {
public:
    unsigned char m_unk40[0x28];
    Eva::EmTextureContainer* m_container;   // 0x68
};

class DynToonRenderingUnitEmtcSimplified : public IDynToonRenderingUnit, public TRUColorCustomizer {
public:
    unsigned char m_unk40[0x10];
    Eva::EmTextureContainer* m_container;   // 0x50
};

}  // namespace DynToon
}  // namespace XG
