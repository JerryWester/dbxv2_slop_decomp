#pragma once
// Members of EmCanvasPortfolio that the game expands in EmDraw::ResetDevice
// (0x18001b530) and GetResourceInfo (0x18001b650), for xgcore only. The class
// still exports them.
#include "Eva/EmCanvas.h"

namespace XG {
namespace Eva {

inline EmCanvasMemoryPool* canvasPool() { return EmCanvasMemoryPool::m_pInstance; }

inline void EmCanvasPortfolio::ResetDevice() {
    EmCanvasMemoryPool* pool = canvasPool();
    for (EmCanvas* canvas = pool->BeginData(); canvas; canvas = pool->NextData()) canvas->ResetDevice();
}

inline unsigned int EmCanvasPortfolio::GetByteSizeTex() {
    unsigned int size = 0;
    EmCanvasMemoryPool* pool = canvasPool();
    for (EmCanvas* canvas = pool->BeginData(); canvas; canvas = pool->NextData()) size += canvas->m_byte_size;
    return size;
}

}  // namespace Eva
}  // namespace XG
