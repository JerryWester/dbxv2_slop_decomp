#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {

// Pools of shader driver buffers. Only the parts EmDraw uses are declared.
class XGCORE_API EmShaderDriverMemoryPool {
public:
    EmShaderDriverMemoryPool(unsigned int shift);
    virtual ~EmShaderDriverMemoryPool();
    static EmShaderDriverMemoryPool* GetInstance();
    static void Initialize(unsigned int shift);
    static void Finalize();

private:
    friend class EmDraw;
    static EmShaderDriverMemoryPool* m_pInstance;
};

class XGCORE_API EmGlobalDriverMemoryPool {
public:
    EmGlobalDriverMemoryPool(unsigned int shift);
    virtual ~EmGlobalDriverMemoryPool();
    static EmGlobalDriverMemoryPool* GetInstance();
    static void Initialize(unsigned int shift);
    static void Finalize();

private:
    friend class EmDraw;
    static EmGlobalDriverMemoryPool* m_pInstance;
};

}  // namespace Eva
}  // namespace XG
