#pragma once
#include "XG/Api.h"
#include <intrin.h>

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

class XGCORE_API Texture2D : public Resource {
public:
#ifdef XGCORE_EXPORTS
    unsigned int GetWidth() const { return m_desc[0]; }
    unsigned int GetHeight() const { return m_desc[1]; }
#else
    unsigned int GetWidth() const;
    unsigned int GetHeight() const;
#endif

    unsigned char m_unk18[0x10];
    const unsigned int* m_desc;  // 0x28  width, height, format, ...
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
    virtual unsigned long long* Allocate(unsigned int qwords, unsigned int align) = 0;  // [4]
};

class XGCORE_API VertexBuffer : public Resource {
};

}  // namespace GE
}  // namespace XG
