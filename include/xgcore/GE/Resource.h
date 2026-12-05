#pragma once
#include "XG/Api.h"
#include <intrin.h>
#include "XG/Singleton.h"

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

    unsigned int Release();                     // returns the count before release (GUESS)

#ifdef XGCORE_EXPORTS
    // Inside xgcore LTCG inlines this (lock inc when the result is unused).
    unsigned int AddRef() { return _InterlockedIncrement(reinterpret_cast<volatile long*>(&m_ref)) - 1; }
#else
    unsigned int AddRef();
#endif
    unsigned int GetRef() const;
    int IsShared() const;

    unsigned char m_unk08[4];
    unsigned int m_ref;     // 0x0c
    int m_shared;           // 0x10
};

enum ShaderStage { };

// Platform-side object of a resource.
struct PlatformResource {
    void* unk00;
    void* resource;  // 0x08  e.g. ID3D11Texture2D
};

struct Texture2DDesc {
    unsigned int width;       // 0x00
    unsigned int height;      // 0x04
    unsigned int format;      // 0x08
    unsigned char unk0c[4];
    int dimension;            // 0x10  6: cube map
    unsigned char unk14[0x34];
    PlatformResource* platform;  // 0x48
};

class XGCORE_API Texture2D : public Resource {
public:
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

    unsigned char m_unk18[0x10];
    Texture2DDesc* m_desc;  // 0x28
};

class XGCORE_API ResourceManager : public Singleton<ResourceManager> {
public:
    void Release(Resource* resource);
};

// Argument slot of a deferred GE command. GUESS: commands are built from
// 8-byte unions, which is why a 4-byte enum is copied through the stack.
union CommandArg {
    unsigned long long u64;
    void* ptr;
    ShaderStage stage;
};

// Deferred command list of a draw context (EmDrawContext +0xc28).
class CommandList {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual unsigned long long* Allocate(unsigned __int64 qwords, unsigned int align) = 0;  // [4]
    virtual void* AllocateBuffer(unsigned __int64 size, unsigned __int64 align) = 0;       // [5] GUESS
};

class XGCORE_API VertexBuffer : public Resource {
};

}  // namespace GE
}  // namespace XG
