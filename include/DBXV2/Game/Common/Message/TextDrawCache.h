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
    // Handle release accesses the cache bitmap/count under this Monitor.
    friend class TextDraw;
    // Derived setup accesses this bitmap/count; original visibility is unknown.
    friend class TextDrawMulti;
public:
    TextDrawCache();
    virtual ~TextDrawCache();

    // Manager and credits teardown call this public buffer reset.
    void ResetBuffer();
    // Base-prefix contract; the original unexported owner may also be Multi.
    void ConfigureBuffer(unsigned int width, unsigned int height,
                           unsigned int cell_width, unsigned int cell_height);

private:
    // Inferred inline helpers of the cell bitmap; both take the Monitor.
    bool IsCellUsed(unsigned int index) const;
    int UseCell();
    void FreeCell(unsigned int index);

    // Manager reset writes each word independently; grouped lifetime clears
    // alone did not identify their types. Exact field meanings remain opaque.
    unsigned int m_unknown08;   // grid width
    unsigned int m_unknown0c;   // grid height
    unsigned int m_unknown10;   // cell width
    unsigned int m_unknown14;   // cell height
    unsigned int m_unknown18;   // cells per page
    unsigned int m_unknown1c;   // bitmap capacity
    unsigned int m_unknown20;   // occupied bitmap slots
    void* m_buffer;             // 0x28, ceil(capacity/8) bytes, XG::HeapFree.
    Monitor m_monitor;          // 0x30, destroyed after the engine lock is released.
    GE::Sampler* m_resource;    // 0x58, CreateSampler output, released under the engine lock.
};

static_assert(sizeof(TextDrawCache) == 0x60, "reviewed cache/base prefix");

}  // namespace Message
}  // namespace Common
}  // namespace Game
}  // namespace XG
