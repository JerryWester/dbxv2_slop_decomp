// XG::DynToon::DynToonRenderingUnitEmtcSimplified
#include "DynToon/DynToonRenderingUnitEmtcSimplified.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmSampler.h"

namespace XG {
namespace DynToon {

using Eva::EmDrawContext;
using Eva::EmGeDeviceContext;
using Eva::EmSamplerMemoryPool;

DynToonRenderingUnitEmtcSimplified::DynToonRenderingUnitEmtcSimplified()
    : IDynToonRenderingUnit(TRU_TYPE_EMTC_SIMPLIFIED),
      m_main_cluster(-1),
      m_blend_cluster(-1),
      m_blend_ratio(0.0f),
      m_container(nullptr) {}

int DynToonRenderingUnitEmtcSimplified::IsExsistCluster(int cluster) const {
    if (m_container && cluster < GetClusterNum() && getTextureId(cluster) >= 0) return 1;
    return 0;
}

void DynToonRenderingUnitEmtcSimplified::SetTexture(EmDrawContext* context, unsigned int slot) const {
    int id = getTextureId(m_blend_ratio < 0.5f ? m_main_cluster : m_blend_cluster);
    if (m_container && id >= 0) {
        m_container->SetTexture(context, slot, id);
        EmSamplerMemoryPool* samplers = EmSamplerMemoryPool::GetInstance();
        if (samplers) samplers->SetSampler(context, (GE::ShaderStage)4, slot, m_sampler_handle);
    }
}

void DynToonRenderingUnitEmtcSimplified::SetShaderParameter(EmDrawContext* context, unsigned int slot) const {
    EmGeDeviceContext* gdc = context->GetGeDeviceContext();
    float params[5][4] = {
        {0.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 0.0f, 1.0f},
        {0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 0.0f, 1.0f},
    };
    BlockCustomColors colors;
    if (GetColorCustomizeColors(colors, slot)) {
        params[0][0] = colors.enable ? 1.0f : 0.0f;
        for (int i = 0; i < 4; ++i) {
            unsigned int color = colors.colors[i];
            params[1 + i][0] = (float)((color >> 16) & 0xff) * (1.0f / 255.0f);
            params[1 + i][1] = (float)((color >> 8) & 0xff) * (1.0f / 255.0f);
            params[1 + i][2] = (float)(color & 0xff) * (1.0f / 255.0f);
            params[1 + i][3] = (float)(color >> 24) * (1.0f / 255.0f);
        }
    }
    gdc->SetPixelShaderConstantF(0x65, params[0], 5);
}

void DynToonRenderingUnitEmtcSimplified::initialize() {
    m_blend_ratio = 0.0f;
    setupColorCustomize();
    m_prepared = 1;
}

}  // namespace DynToon
}  // namespace XG
