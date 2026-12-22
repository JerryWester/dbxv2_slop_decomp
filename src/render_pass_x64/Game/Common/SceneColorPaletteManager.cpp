// XG::Game::Common::SceneColorPaletteManager
#include "Game/Common/SceneColorPaletteManager.h"
#include <xmmintrin.h>
#include "Eva/EmDrawContext.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmMath.h"
#include "Eva/EmTask.h"

namespace XG {
namespace Game {
namespace Common {

using namespace Eva;

inline void SceneColorPaletteManager::Finalize() {
    m_initialized = 0;
    m_drawn = 0;
    for (int i = 0; i < 0x100; ++i) m_params[i].color.value = 0;
}

static inline void setVertex(EmDUtilVertexPC& v, float x, float y, unsigned int color) {
    v.x = x;
    v.y = y;
    v.z = 1.0f;
    v.color = color;
}

SceneColorPaletteManager::SceneColorPaletteManager() : m_initialized(0), m_drawn(0) {
    for (int i = 0; i < 0x100; ++i) m_params[i].color.value = 0;
    m_canvas = 0xffffffff;
}

SceneColorPaletteManager::~SceneColorPaletteManager() { Finalize(); }

void SceneColorPaletteManager::DrawColorPalette(EmDrawContext* context) const {
    if (!m_initialized || m_drawn) return;
    EmGeDeviceContext* device = context->GetGeDeviceContext();
    GE::Blend blend;
    blend.value = 0x1220122;
    device->GetBlendState(0, blend);
    int z_enable, z_write;
    device->GetZBufferState(z_enable, z_write);
    EmCullMode cull;
    device->GetCullMode(cull);
    GE::Blend opaque;
    opaque.value = 0x1220122;
    device->SetBlendState(0, opaque);
    device->SetZBufferState(0, 0);
    device->SetCullMode((EmCullMode)0);

    EmDUtilVertexPC* vertices = static_cast<EmDUtilVertexPC*>(device->AllocCommandBuffer(0x6000, 8));
    unsigned int index = 0;
    for (int y = 0; y < 16; ++y) {
        float y0 = (float)y;
        float y1 = (float)(y + 1);
        for (int x = 0; x < 16; ++x) {
            unsigned int color = m_params[index].color.value;
            float x0 = (float)x;
            float x1 = (float)(x + 1);
            unsigned int base = index * 6;
            setVertex(vertices[base + 0], x0, y0, color);
            setVertex(vertices[base + 1], x0, y1, color);
            setVertex(vertices[base + 2], x1, y0, color);
            setVertex(vertices[base + 3], x1, y0, color);
            setVertex(vertices[base + 4], x0, y1, color);
            setVertex(vertices[base + 5], x1, y1, color);
            ++index;
        }
    }

    // Palette cells to clip space, transposed for the shader.
    EmMatrix m;
    m.Row(0) = EmMathConst::mIdentity.Row(0);
    m.Row(1) = EmMathConst::mIdentity.Row(1);
    m.Row(2) = EmMathConst::mIdentity.Row(2);
    m.Row(3) = EmMathConst::mIdentity.Row(3);
    m.m[0][0] = 2.0f / 16.0f;
    m.m[1][1] = -2.0f / 16.0f;
    m.m[2][2] = 1.0f;
    m.m[3][0] = -1.0f;
    m.m[3][1] = 1.0f;
    m.m[3][2] = -0.0f;
    _MM_TRANSPOSE4_PS(m.r[0], m.r[1], m.r[2], m.r[3]);
    device->SetVertexShaderConstantF(0, &m.m[0][0], 4);
    EmVsDeclContainer::GetInstance()->ApplyVertexDeclaration(context, 1, -1);
    EmDrawUtil::SetShader(context, EMDU_VERTEX_PC);
    device->DrawPrimitiveDirect((EmPrimitiveType)4, 0x200, vertices, sizeof(EmDUtilVertexPC));

    device->SetBlendState(0, blend);
    device->SetZBufferState(z_enable, z_write);
    device->SetCullMode(cull);
}

const SceneColorPaletteManager::PaletteParam& SceneColorPaletteManager::GetColorPaletteParam(int index) const {
    return m_params[index];
}

void SceneColorPaletteManager::Initialize() {
    m_drawn = 0;
    for (int i = 0; i < 0x100; ++i) m_params[i].color.value = 0;
    // 0 stays transparent; 1-15 are distinct debug colours, the rest a ramp.
    m_params[1].color.value = 0xffee1111;
    m_params[2].color.value = 0xff11ee11;
    m_params[3].color.value = 0xff1111ee;
    m_params[4].color.value = 0xffeeee11;
    m_params[5].color.value = 0xff11eeee;
    m_params[6].color.value = 0xffee11ee;
    m_params[7].color.value = 0xffee9911;
    m_params[8].color.value = 0xff11ee99;
    m_params[9].color.value = 0xff9911ee;
    m_params[10].color.value = 0xffeeaaaa;
    m_params[11].color.value = 0xffaaeeaa;
    m_params[12].color.value = 0xffaaaaee;
    m_params[13].color.value = 0xffffffff;
    m_params[14].color.value = 0xff999999;
    m_params[15].color.value = 0xff111111;
    unsigned int ramp = 0xff000000;
    for (int i = 16; i < 0x100; ++i) {
        ramp += 0x30201;
        m_params[i].color.value = ramp;
    }
    m_initialized = 1;
}

void SceneColorPaletteManager::MakeColorPaletteCanvasDesc(EmCanvasDesc& desc) const {
    desc.height = 16;
    desc.sample_type = (EmMultiSampleType)0;
    desc.usage = (EmCanvasUsageId)0;
    desc.format = (EmCanvasFormatId)0;
    desc.size_mode = 0;
    desc.width = 16;
}

void SceneColorPaletteManager::MakeColorPaletteRenderPassTaskState(int arg, RenderPass::SubScenePriority priority) {
    if (!m_initialized) return;
    m_drawn = 0;
    RenderPass::State* state = RenderPass::GetNextTaskState();
    state->m_task.func = taskProcRender;
    state->m_task.name = "Common Color Palette Render";
    state->m_task.arg = arg;
    state->m_task.priority = priority;
    state->m_task.unk18 = 0;
    {
        RenderPass::RasterDesc raster;
        raster.unk00 = 0;
        raster.unk04 = 0;
        state->m_render_flags |= 1;
        state->m_raster = raster;
    }
    {
        RenderPass::TargetDesc target;
        target.color = m_canvas;
        target.depth = 0;
        state->m_flags |= 1;
        state->m_target = target;
    }
    SceneColorPaletteManager** task_data = &state->m_color_palette;
    *task_data = this;
}

void SceneColorPaletteManager::RegisterCanvas(unsigned int canvas) {
    if (m_initialized && canvas != 0 && canvas != 0xffffffff) m_canvas = canvas;
}

void SceneColorPaletteManager::SetColorPaletteParam(int index, const PaletteParam& param) {
    if (m_initialized && index < 0x100 && index != 0) {
        m_params[index] = param;
        m_drawn = 0;
    }
}

void SceneColorPaletteManager::taskProcRender(EmTask& task) {
    RenderPass::RenderTaskWork* work = static_cast<RenderPass::RenderTaskWork*>(task.GetWork());
    RenderPass::State* state = RenderPass::GetTaskState(work->state_index);
    EmDrawContext* context = EmDraw::GetInstance()->GetContext(0);
    RenderPass::BeginRender(context, work);
    SceneColorPaletteManager* manager = state->m_color_palette;
    if (manager && manager->m_initialized && !manager->m_drawn) {
        manager->DrawColorPalette(context);
        state->m_color_palette->m_drawn = 1;
    }
    RenderPass::EndRender(context, work);
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
