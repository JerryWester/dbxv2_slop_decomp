#pragma once
#include "XG/Api.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmHandlePool.h"

namespace XG {
namespace Eva {

class XGCORE_API EmSampler {
public:
    EmSampler() : m_sampler(nullptr) {}
    ~EmSampler() { m_sampler = nullptr; }

    EmResult Create(const GE::SamplerCreationDesc& desc);
    void Release();
    void SetSampler(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot);

    GE::Sampler* m_sampler;  // 0x00
};

template <>
struct EmHandleMagic<EmSampler> {
    enum { value = 0xfc };
};

class XGCORE_API EmSamplerMemoryPool {
public:
    EmSamplerMemoryPool(unsigned int shift);
    virtual ~EmSamplerMemoryPool();

    static EmSamplerMemoryPool* GetInstance();
    static void Initialize(unsigned int shift);
    static void Finalize();

    unsigned int CreateAddSampler(const GE::SamplerCreationDesc& desc);
    void Remove(unsigned int handle);
    void SafeRemove(unsigned int& handle);
    void Release();
    void SetSampler(EmDrawContext* context, GE::ShaderStage stage, unsigned int slot, unsigned int handle);
    EmSampler* GetSampler(unsigned int handle);

    EmHandlePool<EmSampler> m_pool;  // 0x08

private:
    friend class EmSpriteContext;
    friend class EmSpriteSamplerTable;
    friend struct EmSpriteWork;
    friend struct EmTraceSamplers;
    friend class EmTraceEngine;
    friend class EmParticleElementEmitter;
    friend class ModelMeshGroup;
    friend class ModelSamplerArray;
    friend class EmMeshGroup;
    template <class Traits> friend class ModelRenderer;
    friend class EmDraw;
    friend class EmComputeDispatcher;
    friend class EmComputeBatchDispatcher;
    static EmSamplerMemoryPool* m_pInstance;
};

}  // namespace Eva
}  // namespace XG
