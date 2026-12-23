#include "Game/Common/MainFrameCapture.h"
#include "Eva/EmDrawContext.h"
#include "RenderPass/RenderPass.h"

namespace XG {
namespace Game {
namespace Common {

MainFrameCapture::MainFrameCapture()
    : m_canvases(XG_NEW CanvasInfo[1]), m_canvas_capacity(1), m_canvas_num(0) {}

MainFrameCapture::~MainFrameCapture() {
    m_canvas_num = 0;
    if (m_canvases) delete[] m_canvases;
}

void MainFrameCapture::AddCanvasInfo(unsigned int handle) {
    CanvasInfo info(handle);
    if (m_canvas_num == m_canvas_capacity) {
        unsigned int capacity = m_canvas_capacity * 2;
        CanvasInfo* canvases = XG_NEW CanvasInfo[capacity];
        m_canvas_capacity = capacity;
        m_canvas_num = m_canvas_num < capacity ? m_canvas_num : capacity;
        memcpy(canvases, m_canvases, m_canvas_num * sizeof(CanvasInfo));
        delete[] m_canvases;
        m_canvases = canvases;
    }
    m_canvases[m_canvas_num] = info;
    ++m_canvas_num;
}

const int MainFrameCapture::ExistCapture(MainFrameCanvasTag tag) const {
    const MainFrameCapture* self = this;
    if (static_cast<unsigned int>(tag) > 1) return 0;
    return self->m_canvases[static_cast<unsigned int>(tag)].exist;
}

void MainFrameCapture::Finalize() {
    m_canvas_num = 0;
}

const unsigned int MainFrameCapture::GetCanvasHandle(MainFrameCanvasTag tag) const {
    const MainFrameCapture* self = this;
    if (static_cast<unsigned int>(tag) > 1) return 0xffffffff;
    return self->m_canvases[static_cast<unsigned int>(tag)].handle;
}

void MainFrameCapture::OnCapture(MainFrameCanvasTag tag) {
    int index = tag;
    if (index < m_canvas_num && index >= 0) {
        m_canvases[static_cast<unsigned int>(index)].capture = 1;
    }
}

void MainFrameCapture::MakeTask(unsigned int index) {
    RenderPass::State* state = RenderPass::GetNextTaskState();
    state->m_task.func = RenderMainFrameCapture;
    state->m_task.name = "Main Frame Capture";
    state->m_task.arg = 0x6850000;
    state->m_task.priority = 0x3d;
    state->m_task.unk18 = 1;
    RenderPass::TextureDesc textures;
    RenderPass::TextureDesc::Entry entry(index);
    entry.address_u = RenderPass::TextureAddress_Clamp;
    entry.address_v = RenderPass::TextureAddress_Clamp;
    entry.filter_mip = RenderPass::TextureFilter_Point;
    textures.Add(entry);
    state->m_flags |= 4;
    state->m_textures = textures;
    state->CreateSamplers();
    state->m_main_frame_capture = this;
}

void MainFrameCapture::RenderMainFrameCapture(Eva::EmTask& task) {
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(0);
    Eva::EmGeDeviceContext* gedc = context->GetGeDeviceContext();
    RenderPass::RenderTaskWork* work = static_cast<RenderPass::RenderTaskWork*>(task.GetWork());
    MainFrameCapture* self = RenderPass::GetTaskState(work->state_index)->m_main_frame_capture;
    unsigned int num = self->m_canvas_num;
    if (num > 0) {
        RenderPass::BeginRender(context, work);
        Eva::EmTechniqueContainer::GetInstance();
        context->SetCommonMaterial(22);
        context->ApplyCommonMaterial(0);
        float x, y, w, h;
        RenderPass::PostParam param;
        RenderPass::GetScreenSizeByMode(x, y, w, h, &param);
        for (unsigned int i = 0; i < num; ++i) {
            CanvasInfo& info = self->m_canvases[i];
            if (info.capture == 1) {
                Eva::EmCanvasPortfolio::GetInstance()->SetRenderTarget(context, 0, info.handle);
                gedc->ApplyRenderTarget();
                RenderPass::DrawRectangleBase(context, x, y, w, h, 0.0f, 0.0f);
                info.capture = 0;
            }
        }
        gedc->ResetRenderTarget();
        RenderPass::EndRender(context, work);
    }
}

void MainFrameCapture::Reset() {
    unsigned int num = m_canvas_num;
    for (unsigned int i = 0; i < num; ++i) {
        CanvasInfo& info = m_canvases[i];
        info.capture = 0;
        info.exist = 0;
    }
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
