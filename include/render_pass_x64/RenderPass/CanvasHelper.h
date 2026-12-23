#pragma once

// The parts of CanvasHelper that its callers inline.
#include "Eva/EmCanvas.h"
#include "RenderPass/RenderPass.h"

namespace XG {
namespace RenderPass {

template <class ColorBufferId, class DepthBufferId>
inline void CanvasHelper<ColorBufferId, DepthBufferId>::Create(ColorBufferId color_count, DepthBufferId depth_count) {
    m_list.Create(color_count, depth_count);
}

template <class ColorBufferId, class DepthBufferId>
inline Eva::EmResult CanvasHelper<ColorBufferId, DepthBufferId>::Add(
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
inline Eva::EmResult CanvasHelper<ColorBufferId, DepthBufferId>::Add(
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

}  // namespace RenderPass
}  // namespace XG
