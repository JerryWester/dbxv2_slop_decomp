#include "RenderPass/RenderPass.h"
#include "Eva/EmCanvas.h"
#include "XG/Heap.h"

namespace XG {
namespace RenderPass {

template <class ColorBufferId, class DepthBufferId>
CanvasHelper<ColorBufferId, DepthBufferId>::CanvasHelper() = default;

template <class ColorBufferId, class DepthBufferId>
CanvasHelper<ColorBufferId, DepthBufferId>::CanvasHelper(const CanvasHelper& other) = default;

template <class ColorBufferId, class DepthBufferId>
CanvasHelper<ColorBufferId, DepthBufferId>::~CanvasHelper() = default;

template <class ColorBufferId, class DepthBufferId>
void CanvasHelper<ColorBufferId, DepthBufferId>::Create(ColorBufferId color_count, DepthBufferId depth_count) {
    m_list.Create(color_count, depth_count);
}

template <class ColorBufferId, class DepthBufferId>
Eva::EmResult CanvasHelper<ColorBufferId, DepthBufferId>::Add(
    ColorBufferId id, const char* name, const Eva::EmCanvasDesc& desc) {
    CanvasInfo info;
    info.SetName(name);
    Eva::EmCanvasPortfolio* portfolio = Eva::EmCanvasPortfolio::GetInstance();
    Eva::EmResult result{};
    unsigned int handle = portfolio->CreateAddCanvas(&desc, result);
    if (!result) {
        info.m_handle = handle;
        m_list.SetColorBufferInfo(id, info);
        return Eva::EmResult{};
    }
    return result;
}

template <class ColorBufferId, class DepthBufferId>
Eva::EmResult CanvasHelper<ColorBufferId, DepthBufferId>::Add(
    DepthBufferId id, const char* name, const Eva::EmCanvasDesc& desc) {
    CanvasInfo info;
    info.SetName(name);
    Eva::EmCanvasPortfolio* portfolio = Eva::EmCanvasPortfolio::GetInstance();
    Eva::EmResult result{};
    unsigned int handle = portfolio->CreateAddCanvas(&desc, result);
    if (!result) {
        info.m_handle = handle;
        m_list.SetDepthBufferInfo(id, info);
        return Eva::EmResult{};
    }
    return result;
}

template <class ColorBufferId, class DepthBufferId>
unsigned int CanvasHelper<ColorBufferId, DepthBufferId>::GetHandleCB(ColorBufferId id) {
    CanvasInfo* info = m_list.GetColorBufferInfo(id);
    if (!info)
        return 0xffffffff;
    return info->m_handle;
}

template <class ColorBufferId, class DepthBufferId>
unsigned int CanvasHelper<ColorBufferId, DepthBufferId>::GetHandleDB(DepthBufferId id) {
    CanvasInfo* info = m_list.GetDepthBufferInfo(id);
    if (!info)
        return 0xffffffff;
    return info->m_handle;
}

template <class ColorBufferId, class DepthBufferId>
void CanvasHelper<ColorBufferId, DepthBufferId>::Release(bool direct) {
    Eva::EmCanvasPortfolio* portfolio = Eva::EmCanvasPortfolio::GetInstance();

    unsigned int color_count = m_list.GetColorBufferInfoNum();
    for (unsigned int i = 0; i < color_count; ++i) {
        CanvasInfo* info = m_list.GetColorBufferInfo(i);
        if (info->m_handle != 0xffffffff) {
            portfolio->Remove(info->m_handle, direct);
            info->m_handle = 0xffffffff;
        }
    }

    unsigned int depth_count = m_list.GetDepthBufferInfoNum();
    for (unsigned int i = 0; i < depth_count; ++i) {
        CanvasInfo* info = m_list.GetDepthBufferInfo(i);
        if (info->m_handle != 0xffffffff) {
            portfolio->Remove(info->m_handle, direct);
            info->m_handle = 0xffffffff;
        }
    }

    m_list.Release();
}

template <class ColorBufferId, class DepthBufferId>
Eva::EmResult CanvasHelper<ColorBufferId, DepthBufferId>::Swap(unsigned int handle, const Eva::EmCanvasDesc& desc) {
    Eva::EmResult result{};
    Eva::EmCanvasPortfolio::GetInstance()->RecreateCanvas(handle, &desc, result);
    return result;
}

template class RENDERPASS_API CanvasHelper<Game::Common::RenderColorBufferId, Game::Common::RenderDepthBufferId>;

}  // namespace RenderPass
}  // namespace XG
