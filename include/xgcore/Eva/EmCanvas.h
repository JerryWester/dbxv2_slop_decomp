#pragma once
#include "XG/Api.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmHandlePool.h"

namespace XG {
namespace Eva {

// Creation parameters of a canvas (render target, depth buffer or RW texture).
// Only the fields used so far are named.
struct EmCanvasDesc {
    unsigned int m_unk00[3];
    unsigned int width;   // 0x0c
    unsigned int height;  // 0x10
};

// A render target, depth stencil or plain texture owned by EmCanvasPortfolio.
// 0x58 bytes. Field names are GUESSES from how the portfolio uses them.
class XGCORE_API EmCanvas {
public:
    enum {
        USAGE_DEPTH_STENCIL = 2,
        USAGE_DEPTH_TEXTURE = 3,
        USAGE_RW_TEXTURE = 4,
    };

    EmResult Create(const EmCanvasDesc* desc);
    void Release(int direct) {
        if (!direct) EmDraw::GetInstance()->m_contexts[0]->m_ge_device_context.m_res_buffer.m_canvases.Push(this);
        else ReleaseDirect();
    }
    void ReleaseDirect();
    void ResetDevice();
    void LostDevice() {
        if (m_unk14 && !m_no_resize) ReleaseDirect();
    }

    void SetTexture(EmDrawContext* context, unsigned int slot) const;  // folded with SetDepthTexture
    void SetDepthTexture(EmDrawContext* context, unsigned int slot) const;
    void SetVertexTexture(EmDrawContext* context, unsigned int slot) const;
    void SetTexture(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot) const;
    void GetPixelSizeTex(unsigned int& width, unsigned int& height) const;

    unsigned int m_width;      // 0x00
    unsigned int m_height;     // 0x04
    unsigned int m_usage;      // 0x08
    unsigned int m_unk0c;
    unsigned int m_byte_size;  // 0x10
    int m_unk14;               // 0x14
    unsigned char m_unk18[0x18];
    void* m_rw_texture;        // 0x30
    void* m_surface;           // 0x38 (its address is bound as render target / depth stencil)
    unsigned char m_unk40[0x10];
    int m_no_resize;           // 0x50
    unsigned int m_unk54;
};

// Pool entry: canvases are also kept on a list in creation order.
struct EmCanvasNode {
    EmCanvasNode* prev;  // 0x00
    EmCanvas data;       // 0x08
    EmCanvasNode* next;  // 0x60
};

template <>
struct EmHandleMagic<EmCanvasNode> {
    enum { value = 0xf6 };
};

class XGCORE_API EmCanvasMemoryPool {
public:
    EmCanvasMemoryPool(unsigned int shift);
    ~EmCanvasMemoryPool();

    static EmCanvasMemoryPool* GetInstance();
    static void Initialize(unsigned int shift);
    static void Finalize();

    unsigned int Alloc();
    void Free(unsigned int handle);
    const EmCanvas* GetData(unsigned int handle) const { return &m_pool.Find(handle)->data; }
    EmCanvas* GetData(unsigned int handle) { return &m_pool.Find(handle)->data; }
    EmCanvas* BeginData() {
        if (m_pool.m_count == 0) {
            m_iter = nullptr;
            return nullptr;
        }
        m_iter = m_head;
        return &m_iter->data;
    }
    EmCanvas* NextData() {
        if (!m_iter) return nullptr;
        m_iter = m_iter->next;
        if (!m_iter) return nullptr;
        return &m_iter->data;
    }
    void Clear() {
        m_pool.Clear();
        m_head = nullptr;
        m_tail = nullptr;
        m_iter = nullptr;
    }

    EmCanvasNode* m_head;              // 0x00
    EmCanvasNode* m_tail;              // 0x08
    EmCanvasNode* m_iter;              // 0x10
    EmHandlePool<EmCanvasNode> m_pool; // 0x18
    unsigned int m_magic;              // 0x80

    static EmCanvasMemoryPool* m_pInstance;
};

class XGCORE_API EmCanvasPortfolio {
public:
    EmCanvasPortfolio() : m_screen_scale_x(0x400), m_screen_scale_y(0x400) {}
    ~EmCanvasPortfolio() {}
    virtual void vf00() {}

    static EmCanvasPortfolio* GetInstance();
    static EmCanvasPortfolio* Instantiate(const char* file, int line, const char* name);

    unsigned int CreateAddCanvas(const EmCanvasDesc* desc);
    unsigned int CreateAddCanvas(const EmCanvasDesc* desc, EmResult& result);
    unsigned int RecreateCanvas(unsigned int handle, const EmCanvasDesc* desc, EmResult& result);
    void Remove(unsigned int handle, int direct);
    void SafeRemove(unsigned int& handle, int direct);
    void Release();
    void ResetDevice();
    void LostDevice();

    const EmCanvas* GetCanvas(unsigned int handle) const;
    EmCanvas* GetCanvas(unsigned int handle);
    unsigned int GetMaxNum() const { return EmCanvasMemoryPool::m_pInstance->m_pool.m_capacity; }
    unsigned int GetActiveNum() const { return EmCanvasMemoryPool::m_pInstance->m_pool.m_count; }
    unsigned int GetByteSizeTex();

    void SetTexture(EmDrawContext* context, unsigned int slot, unsigned int handle) const;
    void SetDepthTexture(EmDrawContext* context, unsigned int slot, unsigned int handle) const;
    void SetVertexTexture(EmDrawContext* context, unsigned int slot, unsigned int handle) const;
    void SetTexture(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot, unsigned int handle) const;
    void SetRWTexture(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot, unsigned int handle) const;
    void SetRenderTarget(EmDrawContext* context, unsigned int index, unsigned int handle) const;
    void SetDepthStencil(EmDrawContext* context, unsigned int handle) const;

    void SetScreenScale(unsigned int x, unsigned int y);
    void GetScreenScale(unsigned int& x, unsigned int& y) const;

    unsigned int m_screen_scale_x;  // 0x08
    unsigned int m_screen_scale_y;  // 0x0c
};

}  // namespace Eva
}  // namespace XG
