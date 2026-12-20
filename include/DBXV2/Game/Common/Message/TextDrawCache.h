#pragma once
#include "XG/Monitor.h"
#include "GE/Device.h"
#include "XG/Heap.h"

namespace XG {
namespace GE { class Resource; }
namespace Game {
namespace Common {
namespace Message {

// Recovered cache prefix; the remaining drawing/cache API is unreviewed.
class TextDrawCache {
public:
    TextDrawCache() : m_monitor(0) {
        m_buffer = nullptr;
        m_unknown08 = nullptr;
        m_unknown10 = nullptr;
        m_unknown18 = nullptr;
        m_unknown20 = 0;
        GE::EngineLock lock;
        GE::SamplerCreationDesc desc;
        desc.filter_min = 2;
        desc.filter_mag = 2;
        desc.address_u = 1;
        desc.address_v = 1;
        GE::CreateSampler(desc, &m_resource, nullptr);
    }
    virtual ~TextDrawCache();

protected:
    // The derived reset repeats this part of the cache lifetime operation.
    void ResetBuffer() {
        m_unknown08 = nullptr;
        m_unknown10 = nullptr;
        m_unknown18 = nullptr;
        m_unknown20 = 0;
        if (m_buffer) {
            HeapFree(m_buffer);
            m_buffer = nullptr;
        }
    }

private:
    void* m_unknown08;
    void* m_unknown10;
    void* m_unknown18;
    unsigned int m_unknown20;
    void* m_buffer;             // 0x28, freed through XG::HeapFree.
    Monitor m_monitor;          // 0x30, destroyed after the engine lock is released.
    GE::Sampler* m_resource;    // 0x58, CreateSampler output, released under the engine lock.
};

}  // namespace Message
}  // namespace Common
}  // namespace Game
}  // namespace XG
