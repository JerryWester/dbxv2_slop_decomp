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
    // Original visibility unknown; reviewed Manager reset writes this state directly.
    friend class TextDrawManager;
public:
    TextDrawCache() : m_monitor(0) {
        m_buffer = nullptr;
        m_unknown08 = 0;
        m_unknown0c = 0;
        m_unknown10 = 0;
        m_unknown14 = 0;
        m_unknown18 = 0;
        m_unknown1c = 0;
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
        m_unknown08 = 0;
        m_unknown0c = 0;
        m_unknown10 = 0;
        m_unknown14 = 0;
        m_unknown18 = 0;
        m_unknown1c = 0;
        m_unknown20 = 0;
        if (m_buffer) {
            HeapFree(m_buffer);
            m_buffer = nullptr;
        }
    }

private:
    // Manager reset writes each word independently; grouped lifetime clears
    // alone did not identify their types. Exact field meanings remain opaque.
    unsigned int m_unknown08;
    unsigned int m_unknown0c;
    unsigned int m_unknown10;
    unsigned int m_unknown14;
    unsigned int m_unknown18;
    unsigned int m_unknown1c;
    unsigned int m_unknown20;
    void* m_buffer;             // 0x28, freed through XG::HeapFree.
    Monitor m_monitor;          // 0x30, destroyed after the engine lock is released.
    GE::Sampler* m_resource;    // 0x58, CreateSampler output, released under the engine lock.
};

static_assert(sizeof(TextDrawCache) == 0x60, "reviewed cache/base prefix");

}  // namespace Message
}  // namespace Common
}  // namespace Game
}  // namespace XG
