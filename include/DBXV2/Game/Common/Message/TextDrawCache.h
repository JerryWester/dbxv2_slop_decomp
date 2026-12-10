#pragma once
#include "XG/Monitor.h"

namespace XG {
namespace GE { class Resource; }
namespace Game {
namespace Common {
namespace Message {

// Partial lifetime layout; construction and the drawing/cache API are unreviewed.
class TextDrawCache {
public:
    virtual ~TextDrawCache();

private:
    void* m_unknown08;
    void* m_unknown10;
    void* m_unknown18;
    unsigned int m_unknown20;
    void* m_buffer;             // 0x28, freed through XG::HeapFree.
    Monitor m_monitor;          // 0x30, destroyed after the engine lock is released.
    GE::Resource* m_resource;   // 0x58, released while holding the engine lock.
};

}  // namespace Message
}  // namespace Common
}  // namespace Game
}  // namespace XG
