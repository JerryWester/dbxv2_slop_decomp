#include "Game/Common/Message/TextDrawManager.h"
#include "XG/Heap.h"
#include <cstddef>
#include <cstring>

// Call-site ABI view only. The full Multi method remains unreviewed.
extern "C" void sub_1402cc730(XG::Game::Common::Message::TextDrawMulti* receiver);

namespace XG { namespace Game { namespace Common { namespace Message {

inline TextDrawManager::TextDrawManager() : m_monitor(0) {
    static_assert(offsetof(TextDrawManager, m_multi) == 8, "embedded Multi");
    static_assert(offsetof(TextDrawManager, m_monitor) == 0x1a0, "outer Monitor");
    static_assert(offsetof(TextDrawManager, m_maximum) == 0x1c8, "first control");
    static_assert(offsetof(TextDrawManager, m_optional) == 0x1cc, "second control");
    // Retail inlines Multi construction here. Its current TU contract is
    // out of line; retry header visibility after this creating TU exists.
    m_multi.Initialize(192);
    Reset();
}

inline TextDrawManager::~TextDrawManager() {
    Reset();
    m_multi.Reset();
    // Automatic Monitor and Multi destruction follows. Retail inlines the
    // Multi destructor here; this source currently calls its existing body.
}

void TextDrawManager::UpdateSettings(unsigned int maximum, unsigned int optional) {
    if (maximum > m_maximum)
        m_maximum = maximum;
    if (optional)
        m_optional = optional;
}

void TextDrawManager::Reset() {
    // GUESS: the block is represented in Multi, but the native call uses
    // Manager+0x110, so it may actually belong to Manager.
    std::memset(m_multi.m_opaque108, 0, sizeof(m_multi.m_opaque108));
    m_maximum = 0;
    m_optional = 0;
    sub_1402cc730(&m_multi);
    m_multi.ResetBuffer();
    m_multi.m_unknown08 = 1280;
    m_multi.m_unknown0c = 720;
    m_multi.m_unknown10 = 640;
    m_multi.m_unknown14 = 72;
    m_multi.m_unknown18 = 20;
    m_multi.m_unknown1c = 120;
    m_multi.m_buffer = HeapAlloc(nullptr, -1, nullptr, 15, 16);
    // Native dereferences this result without a null check: allocation succeeds.
    std::memset(m_multi.m_buffer, 0, 15);
}

void ReloadSharedTextDrawManager() {
    if (g_141582dc8) {
        delete g_141582dc8;
        g_141582dc8 = nullptr;
    }
    g_141582dc8 = XG_NEW TextDrawManager;
}

void DestroySharedTextDrawManager() {
    if (g_141582dc8) {
        delete g_141582dc8;
        g_141582dc8 = nullptr;
    }
}

TextDrawManager* GetSharedTextDrawManager() {
    return g_141582dc8;
}

}}}}  // namespace XG::Game::Common::Message
