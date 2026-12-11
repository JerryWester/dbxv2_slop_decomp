#include "RenderPass/RenderPass.h"
#include "Eva/EmDrawContext.h"

namespace XG {
namespace RenderPass {

extern "C" int dat_1816e5ff4;
extern "C" int dat_1816e5ff8;
extern "C" float dat_181663310;
extern "C" float dat_181663314;
extern "C" unsigned int dat_1816e5cb8;
extern "C" int dat_1816e5cbc;

int GetLodViewportEnable() {
    unsigned int width, height;
    Eva::EmDraw::GetInstance()->GetFullScreenSize(width, height);
    int enabled = 0;
    if (height >= 720) enabled = dat_1816e5ff4;
    return enabled;
}

void GetLodViewportScale(float& x, float& y) {
    const float sx = dat_181663310;
    const float sy = dat_181663314;
    x = sx;
    y = sy;
}

int GetLodViewportTextureEnable() { return dat_1816e5ff8; }
unsigned int GetRenderLodLevel() { return dat_1816e5cb8; }
int GetRenderLodLowRezEnable() { return dat_1816e5cbc; }

}  // namespace RenderPass
}  // namespace XG
