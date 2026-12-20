// Combined Message compilation group inferred from symbol ordering and
// lifetime inlining. This filename is provisional; Cache/CTextDrawResource
// remain separate owning units until a later scope review.
#include "Game/Common/Message/TextDrawMulti.h"
#include "Game/Common/Message/TextDrawManager.h"
#include "Game/Common/Message/CTextDrawResource.h"
#include "XG/OggyManager.h"
#include "XG/Heap.h"
#include <cstddef>
#include <cstring>
#ifdef interface
#undef interface
#endif

namespace XG { namespace Game { namespace Common { namespace Message {

void TextDrawMulti::Reset() {
    if (m_movie) {
        sub_140790710()->ReleaseMovie(m_movie);
        m_movie = nullptr;
    }
    m_count = 0;
    for (unsigned int i = 0; i < 6; ++i) {
        if (m_params[i]) {
            delete[] m_params[i];
            m_params[i] = nullptr;
        }
    }
    ResetBuffer();
    m_createTextArray = 0;
    m_setupTextL = 0;
    m_setupTextL2 = 0;
    m_getTextWidth = 0;
    m_getTextHeight = 0;
    m_setHtmlText = 0;
    m_setVisibleIndex = 0;
    m_setFontType = 0;
}

void TextDrawMulti::ClearEntries() {
    if (m_movie) {
        ResetBuffer();
        // Initialize must have succeeded when count is nonzero.
        for (unsigned int group = 0; group < 6; ++group) {
            for (unsigned int i = 0; i < m_count; ++i) {
                m_params[group][i].m_scale48 = 1.0f;
                m_params[group][i].m_unknown4c = 0;
                m_params[group][i].m_unknown50 = 0;
                m_params[group][i].m_index64 = -1;
                m_params[group][i].m_unknown68 = 0;
                m_params[group][i].m_unknown6c = 0;
                m_params[group][i].m_unknown70 = 0;
                m_params[group][i].m_unknown74 = 0;
                m_params[group][i].m_unknown78 = 0;
                m_params[group][i].m_unknown80.x = -1.0f;
                m_params[group][i].m_unknown80.y = -1.0f;
                m_params[group][i].m_unknown80.z = -1.0f;
                m_params[group][i].m_unknown80.w = -1.0f;
                m_params[group][i].m_unknown90 = 0;
            }
        }
    }
}

void TextDrawMulti::Initialize(unsigned int count) {
    Reset();
    CTextDrawResource* resource = g_141582dc0;
    if (!resource) {
        resource = XG_NEW CTextDrawResource("data/system/iggy/systext.iggy");
        g_141582dc0 = resource;
    }
    OggyManager* manager = sub_140790710();
    m_count = count;
    for (unsigned int group = 0; group < 6; ++group) {
        m_params[group] = XG_NEW Entry[count];
        for (unsigned int i = 0; i < count; ++i) {
            m_params[group][i].m_scale48 = 1.0f;
            m_params[group][i].m_unknown4c = 0;
            m_params[group][i].m_unknown50 = 0;
            m_params[group][i].m_index64 = -1;
            m_params[group][i].m_unknown68 = 0;
            m_params[group][i].m_unknown6c = 0;
            m_params[group][i].m_unknown70 = 0;
            m_params[group][i].m_unknown74 = 0;
            m_params[group][i].m_unknown78 = 0;
            m_params[group][i].m_unknown7c = 0;
            m_params[group][i].m_unknown80.x = -1.0f;
            m_params[group][i].m_unknown80.y = -1.0f;
            m_params[group][i].m_unknown80.z = -1.0f;
            m_params[group][i].m_unknown80.w = -1.0f;
            m_params[group][i].m_unknown90 = 0;
        }
    }
    unsigned int size = resource->GetSize();
    const void* data = resource->GetData();
    m_movie = manager->CreateMovie(data, size, nullptr, 0);
    OggyUiPrefix* movie = nullptr;
    if (m_movie) {
        m_monitor.Lock();
        m_movie->interface->refresh_slot31(m_movie);
        m_monitor.Unlock();
        movie = m_movie;
    }
    // The native caller requires allocation and movie creation to succeed.
    m_createTextArray = movie->interface->lookup(movie, "CreateTextArray");
    m_setupTextL = m_movie->interface->lookup(m_movie, "SetupTextL");
    m_setupTextL2 = m_movie->interface->lookup(m_movie, "SetupTextL2");
    m_getTextWidth = m_movie->interface->lookup(m_movie, "GetTextWidth");
    m_getTextHeight = m_movie->interface->lookup(m_movie, "GetTextHeight");
    m_setHtmlText = m_movie->interface->lookup(m_movie, "SetHtmlText");
    m_setVisibleIndex = m_movie->interface->lookup(m_movie, "SetVisibleIndex");
    m_setFontType = m_movie->interface->lookup(m_movie, "SetFontType");
    OggyUiNumberPrefix value;
    value.type = 4;
    value.number = static_cast<double>(static_cast<float>(count) + 0.5f);
    m_movie->interface->set_member(m_movie, m_createTextArray, nullptr, 1, &value);
}

void ReloadSharedTextDrawResource() {
    if (g_141582dc0) {
        delete g_141582dc0;
        g_141582dc0 = nullptr;
    }
    g_141582dc0 = XG_NEW CTextDrawResource("data/system/iggy/systext.iggy");
}

// Shared manager implementation; the original source filename is provisional.
inline TextDrawManager::TextDrawManager() : m_monitor(0) {
    static_assert(offsetof(TextDrawManager, m_multi) == 8, "embedded Multi");
    static_assert(offsetof(TextDrawManager, m_monitor) == 0x1a0, "outer Monitor");
    static_assert(offsetof(TextDrawManager, m_maximum) == 0x1c8, "first control");
    static_assert(offsetof(TextDrawManager, m_optional) == 0x1cc, "second control");
    // Shared inline construction is visible in this combined implementation.
    // Standalone Multi constructor emission remains pending in other callers.
    m_multi.Initialize(192);
    Reset();
}

inline TextDrawManager::~TextDrawManager() {
    Reset();
    m_multi.Reset();
    // Automatic Monitor and shared inline Multi destruction follows.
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
    m_multi.ClearEntries();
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
