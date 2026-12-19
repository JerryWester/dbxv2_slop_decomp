// XG::DynToon::DynToonRUController, the rendering unit bases
// (IDynToonRenderingUnit, TRUColorCustomizer) and the cluster drawing the
// rendering units share.
#include "DynToon/DynToonRUController.h"
#include "DynToon/DynToonCustomColor.h"
#include "DynToon/DynToonRendererInterface.h"
#include "DynToon/DynToonRenderingUnits.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmMath.h"
#include "Eva/EmSprite.h"
#include "RenderPass/RenderPass.h"
#include <xmmintrin.h>

namespace XG {
namespace DynToon {

using Eva::EmCanvasPortfolio;
using Eva::EmDraw;
using Eva::EmDrawContext;
using Eva::EmDrawUtil;
using Eva::EmGeDeviceContext;
using Eva::EmMathConst;
using Eva::EmMatrix;
using Eva::EmShaderContext;
using Eva::EmTechniqueContainer;
using Eva::EmViewportRange;
using Eva::EmVsDeclContainer;

namespace {
// GUESS: names of the render pass techniques of each block blend technique.
const RenderPass::RenderTechniqueId kCustomColorTechniques[8] = {
    (RenderPass::RenderTechniqueId)0x5c, (RenderPass::RenderTechniqueId)0x5d, (RenderPass::RenderTechniqueId)0x5e,
    (RenderPass::RenderTechniqueId)0x5f, (RenderPass::RenderTechniqueId)0x60, (RenderPass::RenderTechniqueId)0x61,
    (RenderPass::RenderTechniqueId)0x62, (RenderPass::RenderTechniqueId)0x63,
};
const RenderPass::RenderTechniqueId kTextureBlendTechnique = (RenderPass::RenderTechniqueId)0x5b;

// Default block colour of each TRUColorCustomizeMethod.
const unsigned int kMethodDefaultColors[8] = {
    0x00000000, 0x00000000, 0x7f000000, 0xff000000, 0x7f000000, 0xffffffff, 0xffff7f7f, 0xff007f7f,
};

const unsigned int kBlendOpaque = 0x1220122;  // GUESS: GE::Blend of plain overwrite
}  // namespace

// --- IDynToonRenderingUnit -------------------------------------------------

IDynToonRenderingUnit::IDynToonRenderingUnit(TRUType type)
    : m_prepared(0), m_type(type), m_unchange_sampler_state_option(0), m_sampler_handle(0xffffffff), m_src_sampler_handle(0xffffffff) {}

IDynToonRenderingUnit::~IDynToonRenderingUnit() {}

// --- TRUColorCustomizer ----------------------------------------------------

TRUColorCustomizer::TRUColorCustomizer() : m_enable(0), m_custom_color(nullptr), m_method((TRUColorCustomizeMethod)0) {}

TRUColorCustomizer::~TRUColorCustomizer() {}

// --- DynToonRUController ---------------------------------------------------

void DynToonRUController::DetachTRU() {
    if (m_tru) {
        m_tru->neutralize();
        DynToonRendererInterface::GetInstancePtr()->FreeTRU(m_tru);
    }
    IDynToonRenderingUnit* tru = m_tru;
    if (m_color_customizer) m_color_customizer = nullptr;
    if (tru) m_tru = nullptr;
}

// --- Drawing ---------------------------------------------------------------

void DrawToonClusterCustomColor(unsigned int canvas, const DynToonCluster* cluster, const std::bitset<8>& enables,
                                int technique, const IDynToonSrcTexSetter& src) {
    DrawToonClusterCustomColor(canvas, cluster, enables, technique, src, src, 0.0f);
}

void DrawToonClusterCustomColor(unsigned int canvas, const DynToonCluster* cluster, const std::bitset<8>& enables,
                                int technique, const IDynToonSrcTexSetter& src0, const IDynToonSrcTexSetter& src1,
                                float ratio) {
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmShaderContext* shader = context->GetShaderContext();
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();

    unsigned int screen_width, screen_height;
    context->GetShaderContext()->GetScreenSize2D(screen_width, screen_height);
    portfolio->SetRenderTarget(context, 0, canvas);
    portfolio->SetRenderTarget(context, 1, 0);
    portfolio->SetDepthStencil(context, 0);
    device->ApplyRenderTarget();
    unsigned int width, height;
    portfolio->GetCanvas(canvas)->GetPixelSizeTex(width, height);
    context->GetShaderContext()->SetScreenSize2D(width, height);

    GE::Blend blend = {kBlendOpaque};
    device->SetBlendState(0, blend);
    device->SetAlphaTestState(0);
    device->SetZBufferState(0, 0);
    {
        EmViewportRange viewport;
        viewport.x = 0;
        viewport.y = 0;
        viewport.width = width;
        viewport.height = height;
        viewport.min_z = 0.0f;
        viewport.max_z = 1.0f;
        device->SetViewport(viewport);
    }
    src0.SetTexture(context, 0);
    src1.SetTexture(context, 1);

    if (cluster) {
        unsigned int size, count, stride;
        cluster->EstimateVertexDataSize(&size, &count, &stride);
        device->ClearBuffer(0xf, 0xff000000, 1.0f, 0);
        if (size) {
            Eva::EmDUtilVertexPCU0* vertices =
                static_cast<Eva::EmDUtilVertexPCU0*>(device->AllocCommandBuffer(size, 0x10));
            Eva::EmColor32 color;
            color.value = 0;
            cluster->CreateVertexData(vertices, size, height, width, 1.0f / width, 1.0f / height, 2, color);
            context->GetShaderContext();

            // One buffer for both constants: the block enables (two
            // registers), then the blend ratio.
            float constants[DynToonCluster::NUM_OF_TOON_BLOCKS];
            for (int i = 0; i < DynToonCluster::NUM_OF_TOON_BLOCKS; ++i) constants[i] = enables.test(i) ? 1.0f : 0.0f;
            device->SetVertexShaderConstantF(0xf3, constants, 2);
            constants[0] = ratio;
            constants[1] = 0.0f;
            constants[2] = 0.0f;
            constants[3] = 0.0f;
            device->SetPixelShaderConstantF(0x6e, constants, 1);

            // Pixels to clip space, transposed for the shader.
            float w = (float)width;
            float h = (float)height;
            float rh = 1.0f / (0.0f - h);
            const EmMatrix& id = EmMathConst::mIdentity;
            EmMatrix m;
            m.Row(0) = id.Row(0);
            m.Row(1) = id.Row(1);
            m.Row(2) = id.Row(2);
            m.Row(3) = id.Row(3);
            m.m[0][0] = 2.0f / w;
            m.m[1][1] = rh + rh;
            m.m[2][2] = 1.0f;
            m.m[3][0] = (0.0f + w) / (0.0f - w);
            m.m[3][1] = 1.0f;
            m.m[3][2] = -0.0f;
            _MM_TRANSPOSE4_PS(m.r[0], m.r[1], m.r[2], m.r[3]);
            device->SetVertexShaderConstantF(0, &m.m[0][0], 4);

            shader->SetFixProjectionXEnable(0, nullptr, 1);
            shader->ApplyFixProjXEnable();
            techniques->ApplyTechnique(context, RenderPass::GetTechIndex(kCustomColorTechniques[technique]));
            EmVsDeclContainer::GetInstance()->ApplyVertexDeclaration(context, 4, -1);
            device->DrawPrimitiveDirect((Eva::EmPrimitiveType)5, count, vertices, stride);
        }
    } else {
        device->ClearBuffer(0xf, 0xff00ff00, 1.0f, 0);
    }

    device->SetBlendState(0, blend);
    device->SetZBufferState(1, 1);
    device->SetCullMode((Eva::EmCullMode)2);
    shader->SetScreenSize2D(screen_width, screen_height);
}

void DrawToonTextureBlend(unsigned int canvas, const IDynToonSrcTexSetter& src0, const IDynToonSrcTexSetter& src1,
                          float ratio) {
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmShaderContext* shader = context->GetShaderContext();
    EmTechniqueContainer* techniques = EmTechniqueContainer::GetInstance();
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();

    unsigned int screen_width, screen_height;
    context->GetShaderContext()->GetScreenSize2D(screen_width, screen_height);
    portfolio->SetRenderTarget(context, 0, canvas);
    portfolio->SetRenderTarget(context, 1, 0);
    portfolio->SetDepthStencil(context, 0);
    device->ApplyRenderTarget();
    unsigned int width, height;
    portfolio->GetCanvas(canvas)->GetPixelSizeTex(width, height);
    context->GetShaderContext()->SetScreenSize2D(width, height);

    GE::Blend blend = {kBlendOpaque};
    device->SetBlendState(0, blend);
    device->SetAlphaTestState(0);
    device->SetZBufferState(0, 0);
    {
        EmViewportRange viewport;
        viewport.x = 0;
        viewport.y = 0;
        viewport.width = width;
        viewport.height = height;
        viewport.min_z = 0.0f;
        viewport.max_z = 1.0f;
        device->SetViewport(viewport);
    }
    src0.SetTexture(context, 0);
    src1.SetTexture(context, 1);

    {
        Eva::EmRectFloat rect = {0.0f, 0.0f, (float)width, (float)height};
        Eva::EmRectFloat uv = {0.0f, 0.0f, 1.0f, 1.0f};
        context->GetShaderContext();
        float params[4] = {ratio, 0.0f, 0.0f, 0.0f};
        device->SetPixelShaderConstantF(0x6e, params, 1);
        shader->SetFixProjectionXEnable(0, nullptr, 1);
        techniques->ApplyTechnique(context, RenderPass::GetTechIndex(kTextureBlendTechnique));
        EmDrawUtil::SetVertexDeclaration(context, Eva::EMDU_VERTEX_PT);
        EmDrawUtil::ApplyMatrix2D(context);
        EmDrawUtil::DrawFillRect2DBase(context, rect, uv, 0.0f);
    }

    device->SetBlendState(0, blend);
    device->SetZBufferState(1, 1);
    device->SetCullMode((Eva::EmCullMode)2);
    shader->SetScreenSize2D(screen_width, screen_height);
}

void DrawToonCluster(unsigned int canvas, const DynToonCluster* cluster) {
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    EmShaderContext* shader = context->GetShaderContext();
    EmCanvasPortfolio* portfolio = EmCanvasPortfolio::GetInstance();

    unsigned int screen_width, screen_height;
    context->GetShaderContext()->GetScreenSize2D(screen_width, screen_height);
    portfolio->SetRenderTarget(context, 0, canvas);
    portfolio->SetRenderTarget(context, 1, 0);
    portfolio->SetDepthStencil(context, 0);
    device->ApplyRenderTarget();
    unsigned int height, width;
    EmCanvasPortfolio::GetInstance()->GetCanvas(canvas)->GetPixelSizeTex(width, height);
    context->GetShaderContext()->SetScreenSize2D(width, height);

    GE::Blend blend = {kBlendOpaque};
    device->SetBlendState(0, blend);
    device->SetAlphaTestState(0);
    device->SetZBufferState(0, 0);
    {
        EmViewportRange viewport;
        viewport.x = 0;
        viewport.y = 0;
        viewport.width = width;
        viewport.height = height;
        viewport.min_z = 0.0f;
        viewport.max_z = 1.0f;
        device->SetViewport(viewport);
    }

    if (cluster) {
        unsigned int size, count, stride;
        cluster->EstimateVertexDataSize(&size, &count, &stride);
        device->ClearBuffer(0xf, 0xff000000, 1.0f, 0);
        if (size) {
            Eva::EmDUtilVertexPCU0* vertices =
                static_cast<Eva::EmDUtilVertexPCU0*>(device->AllocCommandBuffer(size, 0x10));
            Eva::EmColor32 color;
            color.value = 0;
            cluster->CreateVertexData(vertices, size, height, width, 1.0f / width, 1.0f / height, 0, color);

            // Off-centre orthographic projection (left 0, right w, bottom h,
            // top 0, near 0, far 1), transposed for the shader.
            float h = (float)height;
            float w = (float)width;
            float rw = 1.0f / (w - 0.0f);
            float rh = 1.0f / (0.0f - h);
            float range = 1.0f / (1.0f - 0.0f);
            const EmMatrix& id = EmMathConst::mIdentity;
            EmMatrix m;
            m.Row(0) = id.Row(0);
            m.Row(1) = id.Row(1);
            m.Row(2) = id.Row(2);
            m.Row(3) = id.Row(3);
            m.m[0][0] = rw + rw;
            m.m[1][1] = rh + rh;
            m.m[2][2] = range;
            m.m[3][0] = -(0.0f + w) * rw;
            m.m[3][1] = -(0.0f + h) * rh;
            m.m[3][2] = -range * 0.0f;
            _MM_TRANSPOSE4_PS(m.r[0], m.r[1], m.r[2], m.r[3]);
            device->SetVertexShaderConstantF(0, &m.m[0][0], 4);

            shader->SetFixProjectionXEnable(0, nullptr, 1);
            EmDrawUtil::SetShader(context, Eva::EMDU_VERTEX_PC);
            EmVsDeclContainer::GetInstance()->ApplyVertexDeclaration(context, 4, -1);
            device->DrawPrimitiveDirect((Eva::EmPrimitiveType)5, count, vertices, stride);
        }
    } else {
        device->ClearBuffer(0xf, 0xff00ff00, 1.0f, 0);
    }

    device->SetZBufferState(1, 1);
    device->SetCullMode((Eva::EmCullMode)2);
    shader->SetScreenSize2D(screen_width, screen_height);
}

// --- TRUColorCustomizer ----------------------------------------------------

int TRUColorCustomizer::GetColorCustomizeBatchColors(BlockCustomColorsMap& colors) const {
    int num = GetCustomizeBlockNum();
    if (!m_custom_color) return 0;
    colors.clear();
    for (int i = 0; i < num; ++i) {
        BlockCustomColors block;
        block.enable = m_custom_color->IsEnabled(i);
        m_custom_color->GetColor(block.colors, 4, i);
        colors[i] = block;
    }
    return 1;
}

int TRUColorCustomizer::GetColorCustomizeBatchColors(BlockCustomColorsList& colors) const {
    int num = GetCustomizeBlockNum();
    if (!m_custom_color) return 0;
    colors.clear();
    for (int i = 0; i < num; ++i) {
        BlockCustomColors block;
        block.enable = m_custom_color->IsEnabled(i);
        m_custom_color->GetColor(block.colors, 4, i);
        colors.push_back(block);
    }
    return 1;
}

int TRUColorCustomizer::GetColorCustomizeColors(BlockCustomColors& colors, unsigned int block) const {
    if (!m_custom_color || block >= GetCustomizeBlockNum()) return 0;
    colors.enable = m_custom_color->IsEnabled(block);
    return m_custom_color->GetColor(colors.colors, 4, block);
}

TRUColorCustomizeMethod TRUColorCustomizer::GetColorCustomizeMethod() const { return m_method; }

int DynToonRUController::IsTRUAttached() const { return m_tru != nullptr; }

int TRUColorCustomizer::ResetAllColorCustomizeColorsToMethodDefault() {
    int num = GetCustomizeBlockNum();
    int count = 0;
    for (int i = 0; i < num; ++i) {
        if (ResetColorCustomizeColorsToMethodDefault(i)) ++count;
    }
    return count;
}

int TRUColorCustomizer::ResetColorCustomizeColorsToMethodDefault(unsigned int block) {
    if (m_method == TRU_COLOR_CUSTOMIZE_METHOD_NONE) return 0;
    BlockCustomColors colors;
    GetColorCustomizeColors(colors, block);
    unsigned int color = kMethodDefaultColors[m_method];
    colors.colors[0] = color;
    colors.colors[1] = color;
    colors.colors[2] = color;
    colors.colors[3] = color;
    return SetColorCustomizeColors(block, colors);
}

int TRUColorCustomizer::SetColorCustomizeBatchColors(const BlockCustomColorsMap& colors) {
    int num = GetCustomizeBlockNum();
    if (!m_custom_color) return 0;
    int count = 0;
    for (int i = 0; i < num; ++i) {
        BlockCustomColorsMap::const_iterator it = colors.find(i);
        if (it == colors.end()) continue;
        m_custom_color->SetEnable(i, it->second.enable);
        m_custom_color->SetColor(i, it->second.colors, 4);
        ++count;
    }
    return count;
}

int TRUColorCustomizer::SetColorCustomizeBatchColors(const BlockCustomColorsList& colors) {
    int num = GetCustomizeBlockNum();
    if (!m_custom_color) return 0;
    int count = 0;
    BlockCustomColorsList::const_iterator it = colors.begin();
    for (int i = 0; i < num && it != colors.end(); ++it, ++i) {
        m_custom_color->SetEnable(i, it->enable);
        m_custom_color->SetColor(i, it->colors, 4);
        ++count;
    }
    return count;
}

int TRUColorCustomizer::SetColorCustomizeColors(unsigned int block, const BlockCustomColors& colors) {
    if (!m_custom_color || block >= GetCustomizeBlockNum()) return 0;
    int result = 1;
    if (!m_custom_color->SetEnable(block, colors.enable)) result = 0;
    if (!m_custom_color->SetColor(block, colors.colors, 4)) result = 0;
    return result;
}

void TRUColorCustomizer::SetColorCustomizeEnable(int enable) { m_enable = enable; }

void TRUColorCustomizer::SetColorCustomizeMethod(TRUColorCustomizeMethod method) { m_method = method; }

// --- DynToonRUController ---------------------------------------------------

void DynToonRUController::attachTRUDytc(DynToonRenderingUnitDytc* tru, DynToonContainer* container) {
    m_tru = tru;
    m_color_customizer = tru;
    tru->m_container = container;
}

void DynToonRUController::attachTRUEmtc(DynToonRenderingUnitEmtc* tru, Eva::EmTextureContainer* container) {
    m_tru = tru;
    m_color_customizer = tru;
    tru->m_container = container;
}

void DynToonRUController::attachTRUEmtcSimplified(DynToonRenderingUnitEmtcSimplified* tru,
                                                  Eva::EmTextureContainer* container) {
    m_tru = tru;
    m_color_customizer = tru;
    tru->m_container = container;
}

// --- TRUColorCustomizer (protected) ----------------------------------------

const std::bitset<8>& TRUColorCustomizer::getBlockCustomColorEnableList() const {
    return m_custom_color->m_enables;
}

const DynToonCluster& TRUColorCustomizer::getCustomColorDynToonCluster() const { return m_custom_color->m_cluster; }

int TRUColorCustomizer::isCustomColorUpToDate() const { return m_custom_color->IsUpToDate(); }

void TRUColorCustomizer::markCustomColorUpToDate() { m_custom_color->MarkUpToDate(); }

void DynToonRUController::setUnchangeSamplerStateOption(int option) { m_tru->setUnchangeSamplerStateOption(option); }

void TRUColorCustomizer::setupColorCustomize() {
    m_enable = 0;
    m_custom_color = DynToonRendererInterface::GetInstancePtr()->AllocCustomColor();
    m_method = (TRUColorCustomizeMethod)0;
}

void TRUColorCustomizer::shutdownColorCustomize() {
    m_enable = 0;
    DynToonRendererInterface::GetInstancePtr()->FreeCustomColor(m_custom_color);
    m_custom_color = nullptr;
    m_method = (TRUColorCustomizeMethod)0;
}

}  // namespace DynToon
}  // namespace XG
