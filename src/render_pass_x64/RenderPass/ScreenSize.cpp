#include "Eva/EmDrawContext.h"
#include "RenderPass/RenderPass.h"

namespace XG {
namespace RenderPass {

void GetScreenSize(unsigned int& width, unsigned int& height) {
    Eva::EmDraw::GetInstance()->GetFullScreenSize(width, height);
}

void GetScreenSize(float& width, float& height) {
    unsigned int w, h;
    Eva::EmDraw::GetInstance()->GetFullScreenSize(w, h);
    width = static_cast<float>(w);
    height = static_cast<float>(h);
}

void GetScreenSizeByMode(float& width, float& height, float& target_width,
                         float& target_height, PostParam* param) {
    if (param->mode == 0) {
        width = param->params[0];
        height = param->params[1];
        target_width = param->params[2];
        target_height = param->params[3];
    } else if (param->mode == -1) {
        unsigned int w, h, scale_x, scale_y;
        Eva::EmDraw::GetInstance()->GetFullScreenSize(w, h);
        Eva::EmCanvasPortfolio::GetInstance()->GetScreenScale(scale_x, scale_y);
        width = static_cast<float>((scale_x * w) >> 10);
        height = static_cast<float>((scale_y * h) >> 10);
        target_width = width;
        target_height = height;
    } else {
        unsigned int w, h;
        Eva::EmDraw::GetInstance()->GetFullScreenSize(w, h);
        w >>= param->mode - 1;
        h >>= param->mode - 1;
        w = w < 1 ? 1 : (w > 8192 ? 8192 : w);
        h = h < 1 ? 1 : (h > 8192 ? 8192 : h);
        width = static_cast<float>(w);
        height = static_cast<float>(h);
        target_width = width;
        target_height = height;
    }
}

}  // namespace RenderPass
}  // namespace XG
