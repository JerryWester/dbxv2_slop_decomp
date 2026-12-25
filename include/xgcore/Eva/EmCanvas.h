#pragma once
#include "XG/Api.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmHandlePool.h"
#include "XG/ComPtr.h"

struct ID3D11Texture2D;
struct ID3D11ShaderResourceView;
struct ID3D11UnorderedAccessView;
struct ID3D11RenderTargetView;
struct ID3D11DepthStencilView;

namespace XG {
namespace Eva {

enum EmCanvasUsageId {};
enum EmCanvasFormatId {};
enum EmMultiSampleType {};
enum EmCanvasModeId {};

// Creation parameters of a canvas (render target, depth buffer or RW texture).
struct EmCanvasDesc {
    EmCanvasDesc() {}
    EmCanvasUsageId usage;           // 0x00
    EmCanvasFormatId format;         // 0x04
    int size_mode;                   // 0x08  0: width/height, -1: screen times the portfolio scale, n: screen >> (n - 1)
    unsigned int width;              // 0x0c
    unsigned int height;             // 0x10
    EmMultiSampleType sample_type;   // 0x14
    unsigned int sample_quality;     // 0x18
    unsigned int flags;              // 0x1c  1: typeless texture format (RW textures)
};

// A render target, depth stencil or plain texture owned by EmCanvasPortfolio.
// 0x58 bytes. Field names are GUESSES.
class XGCORE_API EmCanvas {
public:
    EmCanvas();
    ~EmCanvas();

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
        if (m_size_mode && !m_no_resize) ReleaseDirect();
    }
    void* GetTargetBuffer();
    void* GetTextureBuffer();
    void SetNoResize(int enable);

    void SetTexture(EmDrawContext* context, unsigned int slot) const;  // folded with SetDepthTexture
    void SetDepthTexture(EmDrawContext* context, unsigned int slot) const;
    void SetVertexTexture(EmDrawContext* context, unsigned int slot) const;
    void SetTexture(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot) const;
    void SetRWTexture(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot) const;
    void SetRenderTarget(EmDrawContext* context, unsigned int index) const;
    void SetDepthStencil(EmDrawContext* context) const;
    void GetPixelSizeTex(unsigned int& width, unsigned int& height) const;
    void GetPixelSizeRT(unsigned int& width, unsigned int& height) const;
    EmCanvasModeId GetCanvasMode() const;
    EmMultiSampleType GetMultiSampleType() const;

protected:
    EmResult createTextureAndSurface(unsigned int width, unsigned int height, EmCanvasUsageId usage,
                                     EmCanvasFormatId format, unsigned int flags);
    EmResult createRenderTarget(unsigned int width, unsigned int height, EmCanvasUsageId usage,
                                EmCanvasFormatId format, EmMultiSampleType sample_type, unsigned int sample_quality);
    EmResult createDepthStencilSurface(unsigned int width, unsigned int height, EmCanvasUsageId usage,
                                       EmCanvasFormatId format, EmMultiSampleType sample_type,
                                       unsigned int sample_quality);

private:
    EmResult getErrorCode(long hr);
    EmCanvas(const EmCanvas&);
    EmCanvas& operator=(const EmCanvas&);

public:
    unsigned int m_width;                              // 0x00
    unsigned int m_height;                             // 0x04
    unsigned int m_usage;                              // 0x08
    EmCanvasFormatId m_format;                         // 0x0c
    unsigned int m_byte_size;                          // 0x10
    int m_size_mode;                                   // 0x14  EmCanvasDesc::size_mode
    EmMultiSampleType m_sample_type;                   // 0x18
    unsigned int m_sample_quality;                     // 0x1c
    ComPtr<ID3D11Texture2D> m_texture;                 // 0x20
    ComPtr<ID3D11ShaderResourceView> m_srv;            // 0x28
    ComPtr<ID3D11UnorderedAccessView> m_rw_texture;    // 0x30
    ComPtr<ID3D11RenderTargetView> m_surface;          // 0x38  its address (with m_depth_view after it) is bound
    ComPtr<ID3D11DepthStencilView> m_depth_view;       // 0x40
    ComPtr<ID3D11Texture2D> m_target_texture;          // 0x48
    int m_no_resize;                                   // 0x50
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

    unsigned int Alloc() { return allocCanvas(); }
    void Free(unsigned int handle) { freeCanvas(handle); }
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

private:
    friend class EmCanvasPortfolio;
    friend class EmDrawContext;
    friend EmCanvasMemoryPool* canvasPool();  // LTCG inlined GetInstance
    static EmCanvasMemoryPool* m_pInstance;

    __declspec(noinline) unsigned int allocCanvas();
    __declspec(noinline) void freeCanvas(unsigned int handle);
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
