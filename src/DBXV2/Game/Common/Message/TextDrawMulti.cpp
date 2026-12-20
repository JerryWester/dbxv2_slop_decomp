#include "Game/Common/Message/TextDrawMulti.h"
#include "Game/Common/Message/CTextDrawResource.h"
#include "XG/OggyManager.h"
#include "XG/Heap.h"
#include <cstddef>
#ifdef interface
#undef interface
#endif

namespace XG { namespace Game { namespace Common { namespace Message {

TextDrawMulti::TextDrawMulti() : m_monitor(0) {
    static_assert(offsetof(TextDrawMulti, m_count) == 0x60, "cache prefix");
    static_assert(offsetof(TextDrawMulti, m_params) == 0x68, "six array slots");
    static_assert(offsetof(TextDrawMulti, m_movie) == 0x98, "movie offset");
    static_assert(offsetof(TextDrawMulti, m_monitor) == 0xa0, "monitor offset");
    static_assert(offsetof(TextDrawMulti, m_setFontType) == 0x100, "last handle");
    static_assert(offsetof(TextDrawMulti, m_opaque108) == 0x108, "reviewed prefix end");
    static_assert(sizeof(TextDrawMulti) <= 0x198, "Manager member upper bound");
    m_count = 0;
    m_params[0] = nullptr;
    m_params[1] = nullptr;
    m_params[2] = nullptr;
    m_params[3] = nullptr;
    m_params[4] = nullptr;
    m_params[5] = nullptr;
    m_movie = nullptr;
    m_createTextArray = 0;
    m_setupTextL = 0;
    m_setupTextL2 = 0;
    m_getTextWidth = 0;
    m_getTextHeight = 0;
    m_setHtmlText = 0;
    m_setVisibleIndex = 0;
    m_setFontType = 0;
}

inline TextDrawMulti::~TextDrawMulti() { Reset(); }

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

}}}}  // namespace XG::Game::Common::Message
