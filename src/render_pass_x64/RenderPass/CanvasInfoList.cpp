#include "RenderPass/RenderPass.h"
#include "XG/Heap.h"

namespace XG {
namespace RenderPass {

struct CanvasInfoList::BufferInfo {
    explicit BufferInfo(unsigned int count);

    ~BufferInfo() {
        if (entries)
            delete[] entries;
    }

    CanvasInfo* entries;
    unsigned int count;
};

CanvasInfoList::BufferInfo::BufferInfo(unsigned int count_) {
    entries = XG_NEW CanvasInfo[count_];
    count = count_;
}

void CanvasInfoList::Create(int color_count, int depth_count) {
    Release();
    if (color_count > 0)
        m_color = XG_NEW BufferInfo(color_count);
    else
        m_color = nullptr;
    if (depth_count > 0)
        m_depth = XG_NEW BufferInfo(depth_count);
    else
        m_depth = nullptr;
}

void CanvasInfoList::Release() {
    if (m_color) {
        delete m_color;
        m_color = nullptr;
    }
    if (m_depth) {
        delete m_depth;
        m_depth = nullptr;
    }
}

CanvasInfo* CanvasInfoList::GetColorBufferInfo(unsigned int id) {
    if (!m_color)
        return nullptr;
    return &m_color->entries[id];
}

unsigned int CanvasInfoList::GetColorBufferInfoNum() {
    if (!m_color)
        return 0;
    return m_color->count;
}

CanvasInfo* CanvasInfoList::GetDepthBufferInfo(unsigned int id) {
    if (!m_depth)
        return nullptr;
    return &m_depth->entries[id];
}

unsigned int CanvasInfoList::GetDepthBufferInfoNum() {
    if (!m_depth)
        return 0;
    return m_depth->count;
}

void CanvasInfoList::SetColorBufferInfo(unsigned int id, const CanvasInfo& info) {
    if (m_color)
        m_color->entries[id] = info;
}

void CanvasInfoList::SetDepthBufferInfo(unsigned int id, const CanvasInfo& info) {
    if (m_depth)
        m_depth->entries[id] = info;
}

}  // namespace RenderPass
}  // namespace XG
