#pragma once
#include "XG/Api.h"
#ifdef XGCORE_EXPORTS
#include "Eva/EmHandlePool.h"
#endif

namespace XG {
namespace Eva {

#ifdef XGCORE_EXPORTS
// Raw parameter storage of one shader driver (0x40 bytes) and of one global
// driver (0x20 bytes). The empty constructor and destructor fold into
// NonCopyable's, which the pools' array new/delete pass to the EH iterators.
struct EmShaderDriverBuffer {
    EmShaderDriverBuffer() {}
    ~EmShaderDriverBuffer() {}

    unsigned char data[0x40];
};

struct EmGlobalDriverBuffer {
    EmGlobalDriverBuffer() {}
    ~EmGlobalDriverBuffer() {}

    unsigned char data[0x20];
};

template <>
struct EmHandleMagic<EmShaderDriverBuffer> {
    enum { value = 0xf2 };
};

template <>
struct EmHandleMagic<EmGlobalDriverBuffer> {
    enum { value = 0xf3 };
};
#endif

// Pools of shader driver buffers.
class XGCORE_API EmShaderDriverMemoryPool {
public:
    EmShaderDriverMemoryPool(unsigned int shift);
    virtual ~EmShaderDriverMemoryPool();
    static EmShaderDriverMemoryPool* GetInstance();
    static void Initialize(unsigned int shift);
    static void Finalize();
    unsigned char* GetBuffer(unsigned int handle);

#ifdef XGCORE_EXPORTS
    EmHandlePool<EmShaderDriverBuffer> m_pool;  // 0x08
#endif

private:
    friend class EmDraw;
    friend class IEmShaderDriverParam;
    friend class EmShaderDriverChain;
    static EmShaderDriverMemoryPool* m_pInstance;
};

class XGCORE_API EmGlobalDriverMemoryPool {
public:
    EmGlobalDriverMemoryPool(unsigned int shift);
    virtual ~EmGlobalDriverMemoryPool();
    static EmGlobalDriverMemoryPool* GetInstance();
    static void Initialize(unsigned int shift);
    static void Finalize();
    unsigned int Alloc();
    void Free(unsigned int handle);
    unsigned char* GetBuffer(unsigned int handle);

#ifdef XGCORE_EXPORTS
    EmHandlePool<EmGlobalDriverBuffer> m_pool;  // 0x08
#endif

private:
    friend class EmDraw;
    friend class IEmShaderDriver;
    friend class EmShaderDriverChain;
    static EmGlobalDriverMemoryPool* m_pInstance;
};

}  // namespace Eva
}  // namespace XG
