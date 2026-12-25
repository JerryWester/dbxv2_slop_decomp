#pragma once
#include "XG/Api.h"
#include <intrin.h>
#include "XG/Singleton.h"
#include "XG/ErrorCode.h"

struct ID3D11Buffer;

namespace XG {
namespace GE {

// vftable layout from xgcore exports (symbols/xgcore.classes.h).
class XGCORE_API Resource {
public:
    virtual ~Resource();
    virtual void* GetResource();                // [1]
    virtual void* GetPlatformResource();        // [2]
    virtual unsigned int QuerySize() const;     // [3]
    virtual void ReleaseResource();             // [4]
    virtual void OnLostDevice();                // [5]
    virtual ErrorCode OnResetDevice();          // [6]

    unsigned int Release();                     // returns the count before release (GUESS)

#ifdef XGCORE_EXPORTS
    // Inside xgcore LTCG inlines this (lock inc when the result is unused).
    unsigned int AddRef() { return _InterlockedIncrement(reinterpret_cast<volatile long*>(&m_ref)) - 1; }
#else
    unsigned int AddRef();
#endif
    unsigned int GetRef() const;
    int IsShared() const;

#ifdef XGCORE_EXPORTS
protected:
    explicit Resource(unsigned int type) : m_type(type), m_ref(1), m_shared(0), m_next(nullptr), m_prev(nullptr) {}

public:
#endif
    unsigned int m_type;    // 0x08  GUESS: 4 input layout
    unsigned int m_ref;     // 0x0c
    int m_shared;           // 0x10
    Resource* m_next;       // 0x18
    Resource* m_prev;       // 0x20
};

enum ShaderStage { };
enum GenericBufferType { };
enum PrimitiveType { };

// Platform-side object of a texture: three COM interfaces released (and the
// block freed) by sub_180101220.
struct PlatformResource {
    void* texture;                   // 0x00  ID3D11Texture2D (mapped)
    void* resource;                  // 0x08  e.g. the shader resource view
    void* unk10;                     // 0x10
};

// Creation parameters of a Texture2D; copied whole into Texture2DDesc.
struct TextureCreationDesc {
    unsigned int width;       // 0x00
    unsigned int height;      // 0x04
    unsigned int format;      // 0x08  low byte indexes the DXGI format table dat_18033ff90
    unsigned int mip_levels;  // 0x0c
    int dimension;            // 0x10  1: 2D, 6: cube map (array size)
    unsigned int flags;       // 0x14  1 immutable, 2 render target, 0x10000 dynamic (CPU write),
                              //       0x1000000 unordered access, 0x2000000 immutable
    float scale;              // 0x18  > 0: size relative to the back buffer
    unsigned int unk1c;       // 0x1c
};

// Image to decode through the registered texture loaders.
struct TextureImageDesc {
    const void* data;  // 0x00
};

// D3D11-like platform description (GUESS field names), passed to sub_180102fb0.
struct PlatformTextureDesc {
    unsigned int width;       // 0x20
    unsigned int height;      // 0x24
    unsigned int mip_levels;  // 0x28
    unsigned int array_size;  // 0x2c
    unsigned int unk30;       // 0x30
    unsigned int usage;       // 0x34  D3D11_USAGE
    unsigned int format;      // 0x38  DXGI_FORMAT
    unsigned int bind_flags;  // 0x3c  D3D11_BIND_FLAG
    unsigned int cpu_access;  // 0x40  D3D11_CPU_ACCESS_FLAG
    unsigned int misc_flags;  // 0x44  not initialised by the constructor
};

struct Texture2DDesc : TextureCreationDesc {
    PlatformTextureDesc platform_desc;  // 0x20
    PlatformResource* platform;         // 0x48
};

// Subresource to map: D3D11CalcSubresource(mip, slice, mip_levels).
struct TextureMapIndex {
    // With a constructor, as a function with a local index has no stack check.
    TextureMapIndex() : mip(0), slice(0), mip_levels(0) {}

    unsigned int mip;         // 0x00
    unsigned int slice;       // 0x04
    unsigned int mip_levels;  // 0x08
};

struct TextureMap {
    TextureMap() : pitch(0), data(nullptr) {}

    unsigned int pitch;  // 0x00  row pitch
    void* data;          // 0x08
};

class XGCORE_API Texture2D : public Resource {
    // The DLL exports no copy members.
    Texture2D(const Texture2D&) = delete;
    Texture2D& operator=(const Texture2D&) = delete;

public:
    Texture2D();
    virtual ~Texture2D();
    unsigned int QuerySize() const override;
    void ReleaseResource() override;
    ErrorCode Create(const TextureCreationDesc& desc);
    ErrorCode Create(const TextureImageDesc& desc);
    ErrorCode Create(void* resource);
    ErrorCode Map(const TextureMapIndex& index, TextureMap& map);
    void Unmap(const TextureMapIndex& index);
    void* GetResource() override;
    void* GetPlatformResource() override;
    int IsCubeMap() const;
#ifdef XGCORE_EXPORTS
    unsigned int GetWidth() const { return m_desc->width; }
    unsigned int GetHeight() const { return m_desc->height; }
#else
    unsigned int GetWidth() const;
    unsigned int GetHeight() const;
#endif

    Texture2DDesc* m_desc;  // 0x28
};

struct PlatformResourceManager;

class XGCORE_API ResourceManager : public Singleton<ResourceManager> {
public:
    ResourceManager();
    virtual ~ResourceManager();

    ErrorCode Initialize();
    void Finalize();
    void Collect();
    void LostDevice();
    ErrorCode ResetDevice();
    void Add(Resource* resource);
#ifdef XGCORE_EXPORTS
    __declspec(nothrow) void Release(Resource* resource);  // LTCG knows it does not throw
#else
    void Release(Resource* resource);
#endif
    Resource* GetNext(const Resource* resource) const;

private:
    alignas(8) unsigned char m_cs[0x28];  // 0x08  Monitor (CRITICAL_SECTION)
    Resource* m_head;                     // 0x30
    Resource* m_tail;                     // 0x38
    Resource* m_released;                 // 0x40
    int m_count;                          // 0x48
    PlatformResourceManager* m_platform;  // 0x50
};

// Argument slot of a deferred GE command. GUESS: commands are built from
// 8-byte unions, which is why a 4-byte enum is copied through the stack.
union CommandArg {
    unsigned long long u64;
    void* ptr;
    ShaderStage stage;
    GenericBufferType buffer_type;
    float f;
};

// Deferred command list (DeviceBase +0x10). Commands are qword arrays:
// cmd[0] = (id << 16) | qwords, then the arguments.
class CmdUnit {
public:
    struct Stats {
        Stats() : cmd_qwords(0), buf_qwords(0), tag_count(0) {}

        unsigned __int64 cmd_qwords;
        unsigned __int64 buf_qwords;
        unsigned __int64 tag_count;
    };

    virtual ~CmdUnit() {}
    virtual void Reset() = 0;                                                                        // [1]
    virtual const Stats& GetStats() const = 0;                                                       // [2]
#ifdef XG_GE_CMDUNIT_EXPORT_NAMES
    virtual void AddNewTag(unsigned int priority) = 0;                                               // [3]
    virtual unsigned long long* ReserveCommand(unsigned __int64 qwords, unsigned __int64 align) = 0; // [4]
    virtual unsigned long long* ReserveBuffer(unsigned __int64 size, unsigned __int64 align) = 0;    // [5]
#else
    virtual void SetPriority(unsigned int priority) = 0;                                             // [3] GUESS -> AddNewTag
    virtual unsigned long long* Allocate(unsigned __int64 qwords, unsigned int align) = 0;           // [4] GUESS -> ReserveCommand
    virtual void* AllocateBuffer(unsigned __int64 size, unsigned __int64 align) = 0;                 // [5] GUESS -> ReserveBuffer
#endif
};
typedef CmdUnit CommandList;

// Command unit owned by a device context (EmGeDeviceContext +0x3f8).
class SharedCmdUnit : public CmdUnit {
public:
    XGCORE_API SharedCmdUnit();
    XGCORE_API virtual ~SharedCmdUnit();

    XGCORE_API ErrorCode Create();
    XGCORE_API void Release();

#ifdef XG_GE_CMDUNIT_EXPORT_NAMES
    XGCORE_API virtual void Reset() override;
    XGCORE_API virtual const Stats& GetStats() const override;
    XGCORE_API virtual void AddNewTag(unsigned int priority) override;
    XGCORE_API virtual unsigned long long* ReserveCommand(unsigned __int64 qwords, unsigned __int64 align) override;
    XGCORE_API virtual unsigned long long* ReserveBuffer(unsigned __int64 size, unsigned __int64 align) override;
#endif

    CmdUnit* m_unit;  // 0x08  deleted through its virtual destructor
};

struct IndexBufferCreationDesc {
    IndexBufferCreationDesc() : size(0), usage(0), format(0), data(nullptr) {}

    unsigned int size;    // 0x00 bytes
    unsigned int usage;   // 0x04 0x10000: dynamic
    unsigned int format;  // 0x08 DXGI_FORMAT_R16_UINT / R32_UINT (0x16 / 0x17 here)
    const void* data;     // 0x10
};

// Platform side of a GE buffer (Resource +0x28).
struct BufferDesc {
    unsigned int size;  // 0x00 bytes (GUESS: read by EmGenericBuffer::GetByteSize)
    unsigned char unk04[4];
    unsigned int stride;    // 0x08 bytes per vertex
    unsigned char unk0c[0xc];
    ID3D11Buffer* buffer;  // 0x18
};

struct VertexBufferCreationDesc {
    VertexBufferCreationDesc() : size(0), usage(0), stride(0), data(nullptr) {}

    unsigned int size;    // 0x00 bytes
    unsigned int usage;   // 0x04 0x10000: dynamic
    unsigned int stride;  // 0x08
    const void* data;     // 0x10
};

enum DataChannelLayout : unsigned short {};
enum DataChannelType : unsigned short {};
enum DepthChannelLayout : int {};
enum StencilChannelLayout : int {};

struct RawResourceDataFormat {
    RawResourceDataFormat() : dxgi_format(0), unk04(0) {}
    unsigned int dxgi_format;  // 0x00
    unsigned int unk04;        // 0x04
};

// Pixel format of a resource. xgcore builds the empty one inline; render_pass
// calls the exported constructor and destructor.
class ResourceDataFormat {
public:
#ifdef XGCORE_EXPORTS
    XGCORE_API ResourceDataFormat() : m_raw() {}
    XGCORE_API ResourceDataFormat(DataChannelLayout layout, DataChannelType type);
    XGCORE_API ResourceDataFormat(DepthChannelLayout depth_layout, DataChannelType depth_type,
                                  StencilChannelLayout stencil_layout, DataChannelType stencil_type);
#else
    XGCORE_API ResourceDataFormat();
    XGCORE_API ~ResourceDataFormat();
    XGCORE_API ResourceDataFormat(DataChannelLayout layout, DataChannelType type);
    XGCORE_API ResourceDataFormat(DepthChannelLayout depth_layout, DataChannelType depth_type,
                                  StencilChannelLayout stencil_layout, DataChannelType stencil_type);
#endif
    RawResourceDataFormat m_raw;  // 0x00

private:
    XGCORE_API static RawResourceDataFormat build(DataChannelLayout layout, DataChannelType type);
    XGCORE_API static RawResourceDataFormat build(DepthChannelLayout depth_layout, DataChannelType depth_type,
                                                  StencilChannelLayout stencil_layout, DataChannelType stencil_type);
};

struct GenericBufferCreationDesc {
    GenericBufferCreationDesc() : size(0), flags(0), data(nullptr), unk18(0), stride(0), count(0) {}

    unsigned int size;          // 0x00 bytes
    unsigned int flags;         // 0x04 bind flags (0xa00: vertex buffer + UAV GUESS)
    ResourceDataFormat format;  // 0x08
    const void* data;           // 0x10
    unsigned int unk18;         // 0x18
    unsigned int stride;        // 0x1c structured buffer element size
    unsigned int count;         // 0x20 GUESS: element count
};

class GenericBuffer;

class XGCORE_API VertexBuffer : public Resource {
    // The DLL exports no copy members.
    VertexBuffer(const VertexBuffer&) = delete;
    VertexBuffer& operator=(const VertexBuffer&) = delete;

public:
    VertexBuffer();
    virtual ~VertexBuffer();

    ErrorCode Create(const VertexBufferCreationDesc& desc);
    ErrorCode Create(GenericBuffer* generic, unsigned int stride);
    ErrorCode Map(void** data, unsigned int flags);  // folds with IndexBuffer::Map
    void Unmap();
    const VertexBufferCreationDesc& GetCreationDesc() const;  // imported by DBXV2, not written

    virtual void* GetResource() override;

    BufferDesc* m_desc;  // 0x28
};

class XGCORE_API IndexBuffer : public Resource {
    // The DLL exports no copy members.
    IndexBuffer(const IndexBuffer&) = delete;
    IndexBuffer& operator=(const IndexBuffer&) = delete;

public:
    IndexBuffer();
    virtual ~IndexBuffer();

    ErrorCode Create(const IndexBufferCreationDesc& desc);
    ErrorCode Map(void** data, unsigned int flags);
    void Unmap();

    virtual unsigned int QuerySize() const override;
    virtual void ReleaseResource() override;

    BufferDesc* m_desc;  // 0x28
};

struct InputLayoutCreationDesc;
XGCORE_API ErrorCode CreateIndexBuffer(const IndexBufferCreationDesc& desc, IndexBuffer** buffer, const char* name);
class XGCORE_API InputLayout : public Resource {
public:
    // Only the copies are exported, no moves.
    InputLayout(const InputLayout&) = default;
    InputLayout& operator=(const InputLayout&) = default;

#ifdef XGCORE_EXPORTS
    InputLayout() : Resource(4) {
        m_platform = nullptr;
    }
#else
    InputLayout();
#endif
    virtual void ReleaseResource() override;
    ErrorCode Create(const InputLayoutCreationDesc& desc);

#ifdef XGCORE_EXPORTS
    void* m_platform;  // 0x28  built by CreatePlatformInputLayout
#endif
};
class XGCORE_API VertexShader : public Resource {
    // The DLL exports no copy members.
    VertexShader(const VertexShader&) = delete;
    VertexShader& operator=(const VertexShader&) = delete;

public:
    VertexShader();
    virtual ~VertexShader();

    ErrorCode Create(void* data, unsigned int size);
    virtual void* GetResource() override;
    virtual void ReleaseResource() override;

#ifdef XGCORE_EXPORTS
    struct Impl {
        void* shader;  // 0x00  ID3D11VertexShader*
        Impl() : shader(nullptr) {}
    };
    Impl* m_impl;  // 0x28
#endif
};
class XGCORE_API PixelShader : public Resource {
    // The DLL exports no copy members.
    PixelShader(const PixelShader&) = delete;
    PixelShader& operator=(const PixelShader&) = delete;

public:
    PixelShader();
    virtual ~PixelShader();

    ErrorCode Create(void* data, unsigned int size);
    virtual void* GetResource() override;
    virtual void ReleaseResource() override;

#ifdef XGCORE_EXPORTS
    struct Impl {
        void* shader;  // 0x00  ID3D11PixelShader*
        Impl() : shader(nullptr) {}
    };
    Impl* m_impl;  // 0x28
#endif
};
class XGCORE_API ComputeShader : public Resource {
    // The DLL exports no copy members.
    ComputeShader(const ComputeShader&) = delete;
    ComputeShader& operator=(const ComputeShader&) = delete;

public:
    ComputeShader();
    virtual ~ComputeShader();

    ErrorCode Create(void* data, unsigned int size);
    virtual void* GetResource() override;
    virtual void ReleaseResource() override;

#ifdef XGCORE_EXPORTS
    struct PlatformShader {
        unsigned char unk00[0x10];
        void* d3d_shader;  // 0x10  ID3D11ComputeShader*
    };
    struct Impl {
        PlatformShader* shader;  // 0x00
        Impl() : shader(nullptr) {}
    };
    Impl* m_impl;  // 0x28
#endif
};
XGCORE_API ErrorCode CreateVertexShader(void* data, unsigned int size, VertexShader** shader, const char* name);
XGCORE_API ErrorCode CreatePixelShader(void* data, unsigned int size, PixelShader** shader, const char* name);
XGCORE_API ErrorCode CreateComputeShader(void* data, unsigned int size, ComputeShader** shader, const char* name);
struct ConstantBufferCreationDesc {
    unsigned int size;   // 0x00
    unsigned int usage;  // 0x04
    const void* data;    // 0x08
};

class XGCORE_API ConstantBuffer : public Resource {
    // The DLL exports no copy members.
    ConstantBuffer(const ConstantBuffer&) = delete;
    ConstantBuffer& operator=(const ConstantBuffer&) = delete;

public:
    ConstantBuffer();
    virtual ~ConstantBuffer();

    ErrorCode Create(const ConstantBufferCreationDesc& desc);
    ErrorCode Map(void** data, unsigned int flags);
    void Unmap();

    virtual void* GetPlatformResource() override;
    virtual unsigned int QuerySize() const override;
    virtual void ReleaseResource() override;

    BufferDesc* m_desc;  // 0x28
};
XGCORE_API ErrorCode CreateConstantBuffer(const ConstantBufferCreationDesc& desc, ConstantBuffer** buffer,
                                          const char* name);
class XGCORE_API GenericBuffer : public Resource {
    // The DLL exports no copy members.
    GenericBuffer(const GenericBuffer&) = delete;
    GenericBuffer& operator=(const GenericBuffer&) = delete;

public:
    GenericBuffer();
    virtual ~GenericBuffer();

    ErrorCode Create(const GenericBufferCreationDesc& desc);
    ErrorCode Map(void** data, unsigned int flags);
    void Unmap();

    virtual void* GetPlatformResource() override;
    virtual unsigned int QuerySize() const override;
    virtual void ReleaseResource() override;

    BufferDesc* m_desc;  // 0x28
};

XGCORE_API ErrorCode CreateVertexBuffer(const VertexBufferCreationDesc& desc, VertexBuffer** buffer, const char* name);
XGCORE_API ErrorCode CreateGenericBuffer(const GenericBufferCreationDesc& desc, GenericBuffer** buffer, const char* name);
XGCORE_API ErrorCode CreateVertexBufferFromGenericBuffer(GenericBuffer* generic, unsigned int stride,
                                                         VertexBuffer** buffer, const char* name);
struct SamplerCreationDesc;
class XGCORE_API Sampler : public Resource {
    // The DLL exports no copy members.
    Sampler(const Sampler&) = delete;
    Sampler& operator=(const Sampler&) = delete;

public:
    Sampler();
    virtual ~Sampler();

    ErrorCode Create(const SamplerCreationDesc& desc);
    virtual void* GetPlatformResource() override;
    virtual void ReleaseResource() override;

#ifdef XGCORE_EXPORTS
    struct PlatformSampler {
        void* state;  // 0x00  ID3D11SamplerState*
    };
    struct Impl {
        unsigned int filter_min;      // 0x00
        unsigned int filter_mag;      // 0x04
        unsigned int filter_mip;      // 0x08
        unsigned int unk0c;           // 0x0c
        unsigned int address_u;       // 0x10
        unsigned int address_v;       // 0x14
        unsigned int address_w;       // 0x18
        float mip_lod_bias;           // 0x1c
        unsigned int max_anisotropy;  // 0x20
        unsigned int comparison;      // 0x24
        unsigned int border_color;    // 0x28
        float min_lod;                // 0x2c
        float max_lod;                // 0x30
        PlatformSampler* platform;    // 0x38

        Impl()
            : filter_min(1), filter_mag(1), filter_mip(0), unk0c(0), address_u(1), address_v(1), address_w(1),
              mip_lod_bias(0.0f), max_anisotropy(1), comparison(1), border_color(0xffffffff),
              min_lod(-3.402823466e+38f), max_lod(3.402823466e+38f), platform(nullptr) {}
    };
    Impl* m_impl;  // 0x28
#endif
};
// The defaults are what render_pass and EmSpriteContext::createSampler leave
// alone; the constructor is why render_pass builds one without a /GS cookie.
struct SamplerCreationDesc {
    SamplerCreationDesc()
        : filter_min(1), filter_mag(1), filter_mip(0), unk0c(0), address_u(1), address_v(1), address_w(1),
          mip_lod_bias(0.0f), max_anisotropy(1), comparison(1), border_color(0xffffffff),
          min_lod(-3.402823466e+38f), max_lod(3.402823466e+38f) {}
    unsigned int filter_min;      // 0x00
    unsigned int filter_mag;      // 0x04
    unsigned int filter_mip;      // 0x08
    unsigned int unk0c;
    unsigned int address_u;       // 0x10
    unsigned int address_v;       // 0x14
    unsigned int address_w;       // 0x18
    float mip_lod_bias;           // 0x1c
    unsigned int max_anisotropy;  // 0x20
    unsigned int comparison;      // 0x24
    unsigned int border_color;    // 0x28
    float min_lod;                // 0x2c
    float max_lod;                // 0x30
};
XGCORE_API ErrorCode CreateSampler(const SamplerCreationDesc& desc, Sampler** sampler, const char* name);
struct SampleDesc {
    unsigned int count;
    unsigned int quality;
};

struct SurfaceCreationDesc {
    unsigned int width;          // 0x00
    unsigned int height;         // 0x04
    ResourceDataFormat format;   // 0x08
    float screen_scale;          // 0x10
    SampleDesc msaa;             // 0x14
};

struct SurfaceImpl;

class XGCORE_API Surface : public Resource {
    // The DLL exports no copy members.
    Surface(const Surface&) = delete;
    Surface& operator=(const Surface&) = delete;

public:
    Surface();
    virtual ~Surface();
    virtual void* GetResource() override;
    virtual void ReleaseResource() override;

    ErrorCode Create(const SurfaceCreationDesc& desc);
    ErrorCode Create(Resource* resource, int mip_level, int array_slice);

private:
    SurfaceImpl* m_impl;  // 0x28
};

}  // namespace GE
}  // namespace XG
