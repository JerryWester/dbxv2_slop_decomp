// Combined Message compilation group inferred from symbol ordering and
// lifetime inlining. This filename is provisional; CTextDrawResource remains
// a separate owning unit. Cache lifetime definitions share this compilation group.
#include "Game/Common/Message/TextDrawMulti.h"
#include "Game/Common/Message/TextDraw.h"
#include "Game/Common/Message/TextDrawManager.h"
#include "Game/Common/Message/CTextDrawResource.h"
#include "XG/OggyManager.h"
#include "XG/Heap.h"
#include <cstddef>
#include <cstring>
#include <cmath>
#include <cwchar>
#include <cstdlib>
#include <algorithm>
#include <string>
#include <utility>
#include <vector>
#include "Afx/IFramework.h"
#include "Eva/EmCanvas.h"
#include "RenderPass/OrthoMatrix.h"
#include "GE/DrawUtil.h"
#include "GE/ShaderUtil.h"
#include "Game/Common/GameRenderPass.h"
#ifdef interface
#undef interface
#endif

namespace XG { namespace Game { namespace Common { namespace Message {

// Local client view only. The provider object, vtable and implementation are opaque.
struct Service7921b0Prefix {
    struct Interface {
        void* opaque_slots00[18];
        void (*slot18)(Service7921b0Prefix* self, std::int32_t first, std::int32_t second);
    };
    const Interface* interface;
};
static_assert(offsetof(Service7921b0Prefix::Interface, slot18) == 0x90,
              "observed opaque client slot");
// C++ linkage is deliberate; the original getter name/owner is unknown.
extern Service7921b0Prefix* sub_1407921b0();

// Only the observed client parameters are declared; no middleware type/layout.
extern "C" {
__declspec(dllimport) void IggyPlayerDrawTilesStart(void* player);
__declspec(dllimport) void IggyPlayerDrawTile(void* player, std::int32_t first,
    std::int32_t second, std::int32_t third, std::int32_t fourth, std::int32_t last);
__declspec(dllimport) void IggyPlayerDrawTilesEnd(void* player);
}

// Address-only fallback pointer; its contents and original name are unreviewed.
extern const wchar_t* g_14148e458;
// Current text language, per existing CFontManager/LawDialog callers.
int sub_1402b9920();
// Shared wide-to-narrow helper, identified by its import references and callers.
// Encoding and the final argument's meaning remain unknown; the body is opaque.
void sub_1402ab850(char* output, int count, const wchar_t* text, int last_word);
// Observed shared wide formatter; return is unused and the body is opaque.
void sub_1401be840(wchar_t* output, std::size_t count, const wchar_t* format, ...);

TextDrawCache::TextDrawCache() : m_monitor(0) {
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

TextDrawCache::~TextDrawCache() {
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
    {
        GE::EngineLock lock;
        if (m_resource) {
            m_resource->Release();
            m_resource = nullptr;
        }
    }
}

void TextDrawCache::ResetBuffer() {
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

void TextDrawCache::ConfigureBuffer(unsigned int width, unsigned int height,
                                      unsigned int cell_width,
                                      unsigned int cell_height) {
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
    if (width && height && cell_width && cell_width <= width &&
        cell_height && cell_height <= height) {
        m_unknown10 = cell_width;
        m_unknown14 = cell_height;
        m_unknown08 = width;
        m_unknown0c = height;
        m_unknown18 = (width / cell_width) * (height / cell_height);
        m_unknown1c = 6 * m_unknown18;
        std::size_t bytes = static_cast<std::size_t>(m_unknown1c + 7u) >> 3;
        m_buffer = HeapAlloc(nullptr, -1, nullptr, bytes, 16);
        std::memset(m_buffer, 0, bytes);
    }
}

TextParam::TextParam()
    : m_unknown08(0.0f), m_unknown0c(0.0f), m_width10(1280.0f), m_height14(720.0f),
      m_unknown18(0.0f), m_unknown1c(1.0f), m_unknown20(1.0f),
      m_unknown24(1.0f), m_unknown28(1), m_unknown2c(0), m_unknown30(0),
      m_color34(0u), m_unknown38(1), m_unknown3c(0.0f), m_changeMask40(0xff) {}

TextParam::~TextParam() {}

TextParam& TextParam::CopyChangedFrom(const TextParam& other) {
    SetFloat08(other.m_unknown08);
    SetFloat0c(other.m_unknown0c);
    SetWidth(other.m_width10);
    SetHeight(other.m_height14);
    SetFloat18(other.m_unknown18);
    SetFloat1c(other.m_unknown1c);
    SetFloat20(other.m_unknown20);
    SetFloat24(other.m_unknown24);
    SetWord28(other.m_unknown28);
    SetWord2c(other.m_unknown2c);
    SetWord30(other.m_unknown30);
    SetPackedColor(other.m_color34.value);
    SetWord38(other.m_unknown38);
    float value = other.m_unknown3c;
    if (m_unknown3c != value) {
        m_changeMask40 |= 0x80;
        m_unknown3c = value;
    }
    return *this;
}

void TextParam::SetWord28(unsigned int value) {
    if (m_unknown28 != value) {
        m_changeMask40 |= 0x20;
        m_unknown28 = value;
    }
}

void TextParam::SetWord2c(unsigned int value) {
    if (m_unknown2c != value) {
        m_changeMask40 |= 0x20;
        m_unknown2c = value;
    }
}

void TextParam::SetWord38(unsigned int value) {
    if (m_unknown38 != value) {
        m_changeMask40 |= 0x40;
        m_unknown38 = value;
    }
}

void TextParam::SetPackedColor(unsigned int value) {
    if (m_color34.value != value) {
        m_changeMask40 |= 0x40;
        m_color34.value = value;
    }
}

void TextParam::SetWord30(unsigned int value) {
    if (m_unknown30 != value) {
        m_changeMask40 |= 0x40;
        m_unknown30 = value;
    }
}

void TextParam::SetHeight(float value) {
    if (m_height14 != value) {
        m_changeMask40 |= 0x2;
        m_height14 = value;
    }
}

void TextParam::SetWidth(float value) {
    if (m_width10 != value) {
        m_changeMask40 |= 0x2;
        m_width10 = value;
    }
}

void TextParam::SetFloat24(float value) {
    if (m_unknown24 != value) {
        m_changeMask40 |= 0x10;
        m_unknown24 = value;
    }
}

void TextParam::SetFloat08(float value) {
    if (m_unknown08 != value) {
        m_changeMask40 |= 0x1;
        m_unknown08 = value;
    }
}

void TextParam::SetFloat0c(float value) {
    if (m_unknown0c != value) {
        m_changeMask40 |= 0x1;
        m_unknown0c = value;
    }
}

void TextParam::SetFloat18(float value) {
    if (m_unknown18 != value) {
        m_changeMask40 |= 0x4;
        m_unknown18 = value;
    }
}

void TextParam::SetFloat1c(float value) {
    if (m_unknown1c != value) {
        m_changeMask40 |= 0x8;
        m_unknown1c = value;
    }
}

void TextParam::SetFloat20(float value) {
    if (m_unknown20 != value) {
        m_changeMask40 |= 0x8;
        m_unknown20 = value;
    }
}

TextDraw::~TextDraw() {
    ReleaseSlot();
}

void TextDraw::ReleaseSlot() {
    static_assert(offsetof(TextDraw, m_param) == 8, "parameter member");
    static_assert(offsetof(TextDraw, m_kind) == 0x50, "kind selector");
    static_assert(offsetof(TextDraw, m_slot) == 0x54, "entry slot");
    if (m_kind < 6) {
        TextDrawManager* manager = g_141582dc8;
        if (manager->m_multi.m_movie) {
            TextDrawMulti::Entry& entry = manager->m_multi.m_params[m_kind][m_slot];
            int index = entry.m_index64;
            if (index >= 0) {
                TextDrawCache& cache = manager->m_multi;
                {
                    MonitorLock lock(cache.m_monitor);
                    if (static_cast<unsigned int>(index) < cache.m_unknown1c) {
                        unsigned char* bits = static_cast<unsigned char*>(cache.m_buffer);
                        unsigned char& word = bits[static_cast<unsigned int>(index) >> 3];
                        unsigned int value = word;
                        unsigned int mask = 1u << (index & 7);
                        if (value & mask) {
                            value &= ~mask;
                            word = static_cast<unsigned char>(value);
                            --cache.m_unknown20;
                        }
                    }
                }
                entry.m_index64 = -1;
            }
            entry.m_unknown68 = 0;
            entry.m_unknown6c = 0;
            entry.m_unknown70 = 0;
            manager = g_141582dc8;
        }
        unsigned int slot = m_slot;
        unsigned int kind = m_kind;
        {
            MonitorLock lock(manager->m_monitor);
            unsigned int& word = manager->m_slotUse[kind][slot >> 5];
            unsigned int mask = 1u << (slot & 31);
            if (word & mask)
                word &= ~mask;
        }
        m_kind = 6;
    }
    m_slot = 0;
    m_param.m_changeMask40 = 0xff;
}

float TextDraw::GetEntryFloat50() const {
    return g_141582dc8->m_multi.m_params[m_kind][m_slot].m_unknown50;
}

float TextDraw::GetEntryFloat48() const {
    return g_141582dc8->m_multi.m_params[m_kind][m_slot].m_scale48;
}

float TextDraw::GetEntryFloat4c() const {
    return g_141582dc8->m_multi.m_params[m_kind][m_slot].m_unknown4c;
}

unsigned int TextDraw::GetEntryWord74() const {
    return g_141582dc8->m_multi.m_params[m_kind][m_slot].m_unknown74;
}

int TextDraw::HasSlot() const {
    return m_kind < 6;
}

void TextDraw::SetHtmlText(const wchar_t* text) {
    // Live shared Manager; Initialize succeeded, kind < 6 and slot < count.
    g_141582dc8->m_multi.SetHtmlTextWithDefaultScale(m_kind, m_slot, text);
}

void TextDraw::CallCb690(std::uintptr_t argument) {
    if (m_kind < 6) {
        g_141582dc8->m_multi.DrawEntry(m_kind, m_slot,
            reinterpret_cast<Eva::EmDrawContext*>(argument));
    }
}

void TextDraw::CallCce80(std::uintptr_t argument) {
    // Keep the handle's original pointer-sized interface to the recovered helper.
    g_141582dc8->m_multi.SetHtmlTextFitToWidth(m_kind, m_slot,
        reinterpret_cast<const wchar_t*>(argument));
}

void TextDraw::RefreshParameters() {
    if (m_kind < 6) {
        // Live initialized Manager; the stored slot is below its entry count.
        TextDrawManager* manager = g_141582dc8;
        if (manager->m_multi.m_movie) {
            manager->m_multi.m_params[m_kind][m_slot].m_unknown70 = 0;
        }
        manager->m_multi.m_params[m_kind][m_slot].param.m_changeMask40 = 0xff;
        manager = g_141582dc8;
        float rounded = static_cast<float>(
            std::floor(static_cast<double>(m_param.m_unknown24 * 10.0f + 0.5f)) * 0.1);
        m_param.SetFloat24(rounded);
        manager->m_multi.m_params[m_kind][m_slot].param.CopyChangedFrom(m_param);
        manager->m_multi.RefreshEntry(m_kind, m_slot);
    }
}

void TextDraw::ConfigureSlot(unsigned int kind, unsigned int selector,
                              const wchar_t* text, unsigned int requested,
                              unsigned int cache_value, unsigned int fallback_value,
                              unsigned int word74, unsigned int word90) {
    // Live initialized shared Manager, kind < 6; its six pools have 192 entries.
    ReleaseSlot();
    m_kind = kind;
    TextDrawManager* manager = g_141582dc8;
    unsigned int selected = 0;
    {
        MonitorLock lock(manager->m_monitor);
        // Exhausting the scan leaves the native default index zero.
        for (unsigned int i = 0; i < 192; ++i) {
            unsigned int& word = manager->m_slotUse[kind][i >> 5];
            unsigned int mask = 1u << (i & 31);
            if (!(word & mask)) {
                word |= mask;
                selected = i;
                break;
            }
        }
    }
    m_slot = selected;
    manager = g_141582dc8;
    manager->m_multi.m_params[m_kind][m_slot].param.CopyChangedFrom(m_param);
    manager->m_multi.ConfigureEntryCache(m_kind, m_slot, requested,
                                          cache_value, fallback_value);
    manager->m_multi.m_params[m_kind][m_slot].m_unknown74 = word74;
    manager->m_multi.m_params[m_kind][m_slot].m_unknown78 = selector;
    if (manager->m_multi.m_movie) {
        manager->m_multi.m_params[m_kind][m_slot].m_unknown90 = word90;
    }
    g_141582dc8->m_multi.SetHtmlTextWithDefaultScale(m_kind, m_slot, text);
}

void TextDraw::ConfigureText(unsigned int kind, const wchar_t* text,
                              unsigned int requested, unsigned int cache_value,
                              unsigned int fallback_value) {
    ConfigureSlot(kind, 0, text, requested, cache_value, fallback_value, 0, 0);
    if (text) {
        g_141582dc8->m_multi.SetHtmlTextFitToWidth(m_kind, m_slot, text);
    }
}

void TextDraw::ConfigureTextSlot(unsigned int kind, const wchar_t* text,
                                 unsigned int requested, unsigned int cache_value,
                                 unsigned int fallback_value, unsigned int word74,
                                 unsigned int word90) {
    ConfigureSlot(kind, 0, text, requested, cache_value, fallback_value, word74, word90);
}

int HasSharedTextDrawManager() {
    return g_141582dc8 != nullptr;
}

TextDrawMulti::TextDrawMulti() : m_monitor(0) {
    static_assert(offsetof(TextDrawMulti, m_count) == 0x60, "cache prefix");
    static_assert(offsetof(TextDrawMulti, m_params) == 0x68, "six array slots");
    static_assert(offsetof(TextDrawMulti, m_movie) == 0x98, "movie offset");
    static_assert(offsetof(TextDrawMulti, m_monitor) == 0xa0, "monitor offset");
    static_assert(offsetof(TextDrawMulti, m_setFontType) == 0x100, "last handle");
    static_assert(sizeof(TextDrawMulti) == 0x108, "modeled prefix before Manager bitmap");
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

TextDrawMulti::~TextDrawMulti() { Reset(); }

TextDrawMulti::Entry::Entry() : m_rect54() {}

TextDrawMulti::Entry::~Entry() {}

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

TextDrawMulti::Entry* TextDrawMulti::GetEntry(unsigned int kind, unsigned int slot) {
    // Initialize succeeded; the caller supplies kind < 6 and slot < m_count.
    return &m_params[kind][slot];
}

void TextDrawMulti::CallMovieSlot32(unsigned int first, unsigned int second,
                                    unsigned int third, unsigned int fourth) {
    if (m_movie) {
        m_monitor.Lock();
        m_movie->interface->set_slot32(m_movie, first, second, third, fourth);
        m_monitor.Unlock();
    }
}

void TextDrawMulti::ConfigureEntryCache(unsigned int kind, unsigned int slot,
                                        unsigned int requested,
                                        unsigned int cache_value,
                                        unsigned int fallback_value) {
    if (m_movie) {
        // Initialize succeeded; kind < 6 and slot < m_count. The initialized
        // cache bitmap owns ceil(capacity/8) bytes whenever capacity is nonzero.
        Entry* entry = &m_params[kind][slot];
        if (requested && !fallback_value) {
            int index = entry->m_index64;
            if (index < 0) {
                {
                    MonitorLock lock(TextDrawCache::m_monitor);
                    index = -1;
                    unsigned int capacity = m_unknown1c;
                    if (m_unknown20 < capacity) {
                        unsigned char* bits = static_cast<unsigned char*>(m_buffer);
                        for (unsigned int i = 0; i < capacity; ++i) {
                            unsigned int value = bits[i >> 3];
                            if (!(value & (1u << (i & 7)))) {
                                bits[i >> 3] = static_cast<unsigned char>(
                                    value | (1u << (i & 7)));
                                index = static_cast<int>(i);
                                ++m_unknown20;
                                break;
                            }
                        }
                    }
                }
                entry->m_index64 = index;
            }
            if (index >= 0) {
                entry->m_unknown68 = cache_value;
                entry->m_unknown6c = 0;
            } else {
                entry->m_unknown68 = 0;
                entry->m_unknown6c = fallback_value;
            }
        } else {
            int index = entry->m_index64;
            if (index >= 0) {
                {
                    MonitorLock lock(TextDrawCache::m_monitor);
                    if (static_cast<unsigned int>(index) < m_unknown1c) {
                        unsigned int bit = static_cast<unsigned int>(index) & 7;
                        unsigned char* byte = static_cast<unsigned char*>(m_buffer)
                                              + (static_cast<unsigned int>(index) >> 3);
                        unsigned int value = *byte;
                        if (value & (1u << bit)) {
                            *byte = static_cast<unsigned char>(value & ~(1u << bit));
                            --m_unknown20;
                        }
                    }
                }
                entry->m_index64 = -1;
            }
            entry->m_unknown68 = 0;
            entry->m_unknown6c = fallback_value;
        }
        entry->m_unknown70 = 0;
    }
}

void TextDrawMulti::DrawTileCallback(void* player, void* payload) {
    // Caller supplies the initialized owner and the proved 32-byte command.
    const DrawTileCommand* command = static_cast<const DrawTileCommand*>(payload);
    TextDrawMulti* owner = command->owner;
    unsigned int slot = command->slot;
    unsigned int kind = command->kind;
    OggyUiPrefix* movie = owner->m_movie;
    if (!movie || player != movie->interface->get_slot34(movie)) {
        return;
    }
    movie = owner->m_movie;
    auto visible_index = owner->m_setVisibleIndex;
    OggyUiNumberPrefix values[3];
    values[0].type = 4;
    values[0].number = static_cast<double>(static_cast<float>(kind) + 0.5f);
    values[1].type = 4;
    values[1].number = static_cast<double>(static_cast<float>(slot) + 0.5f);
    values[2].type = 3;
    values[2].word = 1;
    movie->interface->set_member(movie, visible_index, nullptr, 3, values);

    Afx::IFramework* framework = Afx::IFramework::GetInstance();
    Service7921b0Prefix* service = sub_1407921b0();
    service->interface->slot18(service, command->rect.value0, command->rect.value4);
    IggyPlayerDrawTilesStart(player);
    IggyPlayerDrawTile(player, command->rect.value0, command->rect.value4,
                       command->rect.value8, command->rect.valuec, 0);
    IggyPlayerDrawTilesEnd(player);
    service = sub_1407921b0();
    const Service7921b0Prefix::Interface* functions = service->interface;
    functions->slot18(service, framework->GetViewportX(), framework->GetViewportY());

    movie = owner->m_movie;
    values[2].word = 0;
    movie->interface->set_member(movie, owner->m_setVisibleIndex, nullptr, 3, values);
}

void TextDrawMulti::DrawDirectCallback(void* player, void* payload) {
    // Caller supplies the initialized owner and the proved 32-byte command.
    const DrawTileCommand* command = static_cast<const DrawTileCommand*>(payload);
    TextDrawMulti* owner = command->owner;
    unsigned int slot = command->slot;
    unsigned int kind = command->kind;
    OggyUiPrefix* movie = owner->m_movie;
    if (!movie || player != movie->interface->get_slot34(movie)) {
        return;
    }
    movie = owner->m_movie;
    auto visible_index = owner->m_setVisibleIndex;
    OggyUiNumberPrefix values[3];
    values[0].type = 4;
    values[0].number = static_cast<double>(static_cast<float>(kind) + 0.5f);
    values[1].type = 4;
    values[1].number = static_cast<double>(static_cast<float>(slot) + 0.5f);
    values[2].type = 3;
    values[2].word = 1;
    movie->interface->set_member(movie, visible_index, nullptr, 3, values);

    Afx::IFramework* framework = Afx::IFramework::GetInstance();
    Service7921b0Prefix* service = sub_1407921b0();
    const Service7921b0Prefix::Interface* functions = service->interface;
    std::int32_t origin_y = framework->GetViewportY();
    origin_y += command->rect.value4;
    functions->slot18(service, framework->GetViewportX() + command->rect.value0, origin_y);
    IggyPlayerDrawTilesStart(player);
    IggyPlayerDrawTile(player, command->rect.value0, command->rect.value4,
                       command->rect.value8, command->rect.valuec, 0);
    IggyPlayerDrawTilesEnd(player);
    service = sub_1407921b0();
    functions = service->interface;
    functions->slot18(service, framework->GetViewportX(), framework->GetViewportY());

    movie = owner->m_movie;
    values[2].word = 0;
    movie->interface->set_member(movie, owner->m_setVisibleIndex, nullptr, 3, values);
}

void TextDrawMulti::GetViewportRect(unsigned int kind, unsigned int slot,
                                     TextRect& output) {
    // Initialize succeeded; kind < 6 and slot < m_count. Output owns 16 bytes.
    Entry* entry = GetEntry(kind, slot);
    Afx::IFramework* framework = Afx::IFramework::GetInstance();
    output.value0 = framework->GetViewportWidth() * entry->m_rect54.value0 / 1280;
    output.value8 = framework->GetViewportWidth() * entry->m_rect54.value8 / 1280;
    output.value4 = framework->GetViewportHeight() * entry->m_rect54.value4 / 720;
    output.valuec = framework->GetViewportHeight() * entry->m_rect54.valuec / 720;
}

void TextDrawMulti::GetCachePosition(unsigned int kind, unsigned int slot,
                                      float& x, float& y) {
    if (m_movie) {
        // Initialized arrays and nonzero cache cell dimensions/cells per page;
        // kind < 6, slot < m_count. Each output refers to a distinct float.
        Entry* entry = &m_params[kind][slot];
        if (entry->m_index64 >= 0) {
            unsigned int cell = static_cast<unsigned int>(entry->m_index64) % m_unknown18;
            unsigned int rows = m_unknown0c / m_unknown14;
            float left = static_cast<float>((cell / rows) * m_unknown10 + 8u);
            float top = static_cast<float>((cell % rows) * m_unknown14 + 8u);
            float width = static_cast<float>(m_unknown10 - 16u);
            float height = static_cast<float>(m_unknown14 - 16u);
            float aligned_x = 0.0f;
            switch (entry->param.m_unknown28) {
            case 0: aligned_x = left; break;
            case 1: aligned_x = (width - entry->param.m_width10) * 0.5f + left; break;
            case 2: aligned_x = width - entry->param.m_width10 + left; break;
            }
            x = aligned_x;
            float aligned_y = 0.0f;
            switch (entry->param.m_unknown2c) {
            case 0: aligned_y = top; break;
            case 1: aligned_y = (height - entry->param.m_height14) * 0.5f + top; break;
            case 2: aligned_y = height - entry->param.m_height14 + top; break;
            }
            y = aligned_y;
            x -= entry->param.m_unknown08;
            y -= entry->param.m_unknown0c;
            return;
        }
    }
    x = 0.0f;
    y = 0.0f;
}

Eva::EmCanvas* GetTextCanvas(unsigned int page) {
    // Native precondition: page < 7. These are observed enum values.
    CanvasId canvases[7] = {
        static_cast<CanvasId>(7), static_cast<CanvasId>(8), static_cast<CanvasId>(9),
        static_cast<CanvasId>(10), static_cast<CanvasId>(11), static_cast<CanvasId>(12),
        static_cast<CanvasId>(13)
    };
    unsigned int handle = GameRenderPass::GetInstancePtr()->GetTextureHandle(canvases[page]);
    return Eva::EmCanvasPortfolio::GetInstance()->GetCanvas(handle);
}

// Behavior-derived name; the original owner and unexported name are unknown.
void DrawTextCanvasRect(Eva::EmDrawContext* context, unsigned int page,
                        float x, float y, float width, float height) {
    // The selected page and page0 canvas must already exist; page < 7.
    GE::DeviceWin32Dx11* device = context->GetGeDevice();
    GetTextCanvas(page)->SetRenderTarget(context, 0);
    context->GetGeDeviceContext()->ApplyRenderTarget();

    unsigned int canvas_width;
    unsigned int canvas_height;
    GetTextCanvas(0)->GetPixelSizeRT(canvas_width, canvas_height);
    Afx::IFramework* framework = Afx::IFramework::GetInstance();
    float viewport_x_scale = static_cast<float>(framework->GetViewportWidth()) * (1.0f / 1280.0f);
    float viewport_y_scale = static_cast<float>(framework->GetViewportHeight()) * (1.0f / 720.0f);
    float canvas_x_scale = static_cast<float>(canvas_width) * (1.0f / 1280.0f);
    float canvas_y_scale = static_cast<float>(canvas_height) * (1.0f / 720.0f);
    x *= viewport_x_scale;
    y *= viewport_y_scale;
    device->SetViewport(0, 0, canvas_width, canvas_height, 0.0f, 1.0f);
    GE::ShaderUtil::SetShader(*device, 0);
    GE::Blend blend = {0x01220122};
    device->SetBlendState(0, blend);
    device->SetColorWrite(15, 0);

    Eva::EmMatrix transform;
    RenderPass::SetOrthoOffCenterLH(transform, 0.0f, static_cast<float>(canvas_width),
                                  static_cast<float>(canvas_height), 0.0f, 0.0f, 1.0f);
    _MM_TRANSPOSE4_PS(transform.r[0], transform.r[1], transform.r[2], transform.r[3]);
    device->SetVertexShaderConstantFloat(0, &transform.m[0][0], 4);

    Vector4 rect = {x, y, x + canvas_x_scale * width, y + canvas_y_scale * height};
    Color color = {0};
    GE::DrawUtil::DrawFillRect2D(*device, rect, color, 0.0f);
    context->GetGeDeviceContext()->ResetRenderTarget();
}

// Behavior-derived name; the original owner and unexported name are unknown.
void DrawTextCanvasDecal(Eva::EmDrawContext* context, unsigned int page,
                        float source_x, float source_y, float source_width, float source_height,
                        float x, float y, float width, float height, float alpha,
                        GE::Sampler* sampler) {
    if (!(alpha > 0.0f)) return;
    // The selected/page0 canvases exist and both canvas and viewport dimensions
    // are nonzero. The optional sampler is borrowed from the owning Cache.
    GE::DeviceWin32Dx11* device = context->GetGeDevice();
    device->ResetSurface(0);
    Afx::ScreenInfo screen = *Afx::IFramework::GetInstance()->DoGetScreenInfo(0);
    device->SetViewport(screen.viewport_x, screen.viewport_y,
                        screen.viewport_width, screen.viewport_height, 0.0f, 1.0f);
    device->SetRawTexture(0, GetTextCanvas(page)->GetTextureBuffer());
    if (sampler) device->SetSampler(static_cast<GE::ShaderStage>(4), 0, sampler);
    GE::Blend blend = {alpha >= 1.0f ? 0x06220622u : 0x06250625u};
    device->SetBlendState(0, blend);

    unsigned int canvas_width;
    unsigned int canvas_height;
    GetTextCanvas(0)->GetPixelSizeRT(canvas_width, canvas_height);
    Afx::IFramework* framework = Afx::IFramework::GetInstance();
    float viewport_x_scale = static_cast<float>(framework->GetViewportWidth()) * (1.0f / 1280.0f);
    float viewport_y_scale = static_cast<float>(framework->GetViewportHeight()) * (1.0f / 720.0f);
    float canvas_x_scale = static_cast<float>(canvas_width) * (1.0f / 1280.0f);
    float canvas_y_scale = static_cast<float>(canvas_height) * (1.0f / 720.0f);
    source_x *= viewport_x_scale;
    source_y *= viewport_y_scale;
    x *= viewport_x_scale;
    y *= viewport_y_scale;

    Eva::EmMatrix transform;
    RenderPass::SetOrthoOffCenterLH(transform, 0.0f, static_cast<float>(screen.viewport_width),
                                  static_cast<float>(screen.viewport_height), 0.0f, 0.0f, 1.0f);
    _MM_TRANSPOSE4_PS(transform.r[0], transform.r[1], transform.r[2], transform.r[3]);
    device->SetVertexShaderConstantFloat(0, &transform.m[0][0], 4);

    float inv_width = 1.0f / static_cast<float>(canvas_width);
    float inv_height = 1.0f / static_cast<float>(canvas_height);
    Vector4 rect = {x, y, x + canvas_x_scale * width, y + canvas_y_scale * height};
    Vector4 uv = {source_x * inv_width, source_y * inv_height,
                 (source_x + canvas_x_scale * source_width) * inv_width,
                 (source_y + canvas_y_scale * source_height) * inv_height};
    if (alpha >= 1.0f) {
        GE::ShaderUtil::SetShader(*device, 1);
        GE::DrawUtil::DrawDecalRect2D(*device, rect, uv, 0.0f);
    } else {
        GE::ShaderUtil::SetShader(*device, 2);
        int alpha_byte = static_cast<int>(alpha * 255.0f);
        Color color = {0x00ffffffu | (static_cast<unsigned int>(alpha_byte) << 24)};
        GE::DrawUtil::DrawDecalRect2D(*device, rect, uv, color, 0.0f);
    }
}

// Behavior-derived name. Initialize succeeded; kind < 6, slot < m_count,
// and the configured grid has nonzero rows, cells-per-page and cell dimensions.
void TextDrawMulti::DrawEntry(unsigned int kind, unsigned int slot,
                             Eva::EmDrawContext* context) {
    if (!m_movie) return;
    Entry* entry = m_params[kind] + slot;
    if (entry->m_index64 >= 0) {
        unsigned int index = static_cast<unsigned int>(entry->m_index64);
        unsigned int page = index / m_unknown18;
        unsigned int within_page = index % m_unknown18;
        unsigned int rows = m_unknown0c / m_unknown14;
        unsigned int cell_x = (within_page / rows) * m_unknown10;
        unsigned int cell_y = (within_page % rows) * m_unknown14;
        if (!entry->m_unknown70) {
            DrawTextCanvasRect(context, page, static_cast<float>(cell_x),
                               static_cast<float>(cell_y), static_cast<float>(m_unknown10),
                               static_cast<float>(m_unknown14));
            DrawTileCommand* command = static_cast<DrawTileCommand*>(
                context->GetGeDevice()->AllocCommandBuffer(sizeof(DrawTileCommand), 8));
            command->owner = this;
            command->kind = kind;
            command->slot = slot;
            GetViewportRect(kind, slot, command->rect);
            void* target = GetTextCanvas(page)->GetTargetBuffer();
            m_movie->DrawRegion(context, DrawTileCallback, command, target, nullptr, 0, 0, nullptr);
            entry->m_unknown70 = 1;
        }
        float left = static_cast<float>(entry->m_rect54.value0);
        float top = static_cast<float>(entry->m_rect54.value4);
        float text_width = static_cast<float>(entry->m_rect54.value8 - entry->m_rect54.value0);
        float text_height = static_cast<float>(entry->m_rect54.valuec - entry->m_rect54.value4);
        unsigned int adjusted = 0;
        if (m_movie && m_params[kind][slot].m_index64 >= 0)
            adjusted = m_params[kind][slot].m_unknown68;
        float draw_x;
        float draw_y;
        float draw_width;
        float draw_height;
        if (adjusted) {
            float offset_x = 0.0f;
            float offset_y = 0.0f;
            float scale_x = 1.0f;
            float scale_y = 1.0f;
            if (m_movie && m_params[kind][slot].m_index64 >= 0) {
                Entry* scaled = m_params[kind] + slot;
                float cache_x;
                float cache_y;
                GetCachePosition(kind, slot, cache_x, cache_y);
                float bounds_width = static_cast<float>(scaled->m_rect54.value8 - scaled->m_rect54.value0);
                float bounds_height = static_cast<float>(scaled->m_rect54.valuec - scaled->m_rect54.value4);
                scale_x = scaled->param.m_unknown1c * (4.0f / 3.0f);
                scale_y = scaled->param.m_unknown20 * (4.0f / 3.0f);
                switch (scaled->param.m_unknown28) {
                case 1: offset_x = (bounds_width - bounds_width * scale_x) * 0.5f - cache_x; break;
                case 2: offset_x = bounds_width - bounds_width * scale_x - cache_x; break;
                default: offset_x = -cache_x; break;
                }
                switch (scaled->param.m_unknown2c) {
                case 1: offset_y = (bounds_height - bounds_height * scale_y) * 0.5f - cache_y; break;
                case 2: offset_y = bounds_height - bounds_height * scale_y - cache_y; break;
                default: offset_y = -cache_y; break;
                }
            }
            draw_x = left + offset_x;
            draw_y = top + offset_y;
            draw_width = scale_x * text_width;
            draw_height = scale_y * text_height;
        } else {
            float cache_x;
            float cache_y;
            GetCachePosition(kind, slot, cache_x, cache_y);
            draw_x = left - cache_x;
            draw_y = top - cache_y;
            draw_width = text_width;
            draw_height = text_height;
        }
        DrawTextCanvasDecal(context, page, left, top, text_width, text_height,
                            draw_x, draw_y, draw_width, draw_height,
                            m_params[kind][slot].param.m_unknown24, m_resource);
    } else if (entry->m_unknown6c) {
        float left = static_cast<float>(entry->m_rect54.value0);
        float top = static_cast<float>(entry->m_rect54.value4);
        float text_width = static_cast<float>(entry->m_rect54.value8 - entry->m_rect54.value0);
        float text_height = static_cast<float>(entry->m_rect54.valuec - entry->m_rect54.value4);
        float source_x;
        float source_y;
        if (!entry->m_unknown70) {
            float clear_x = 0.0f;
            float clear_y = 0.0f;
            float clear_width;
            float clear_height;
            if (left >= 8.0f) {
                clear_x = left - 8.0f;
                clear_width = 16.0f;
            } else {
                clear_width = left + 8.0f;
            }
            clear_width += text_width;
            if (clear_width + clear_x > 1280.0f) clear_width = 1280.0f - clear_x;
            if (top >= 8.0f) {
                clear_y = top - 8.0f;
                clear_height = 16.0f;
            } else {
                clear_height = top + 8.0f;
            }
            clear_height += text_height;
            if (clear_height + clear_y > 720.0f) clear_height = 720.0f - clear_y;
            DrawTextCanvasRect(context, 6, clear_x, clear_y, clear_width, clear_height);
            DrawTileCommand* command = static_cast<DrawTileCommand*>(
                context->GetGeDevice()->AllocCommandBuffer(sizeof(DrawTileCommand), 8));
            command->owner = this;
            command->kind = kind;
            command->slot = slot;
            GetViewportRect(kind, slot, command->rect);
            void* target = GetTextCanvas(6)->GetTargetBuffer();
            m_movie->DrawRegion(context, DrawTileCallback, command, target, nullptr, 0, 0, nullptr);
            entry->m_unknown80.x = left;
            entry->m_unknown80.y = top;
            entry->m_unknown80.z = entry->param.m_unknown08;
            entry->m_unknown80.w = entry->param.m_unknown0c;
            entry->m_unknown70 = 1;
            source_x = left;
            source_y = top;
            entry = m_params[kind] + slot;
        } else {
            source_x = entry->m_unknown80.x;
            source_y = entry->m_unknown80.y;
        }
        DrawTextCanvasDecal(context, 6, source_x, source_y, text_width, text_height,
                            left, top, text_width, text_height, entry->param.m_unknown24, m_resource);
    } else {
        DrawTileCommand* command = static_cast<DrawTileCommand*>(
            context->GetGeDevice()->AllocCommandBuffer(sizeof(DrawTileCommand), 8));
        command->owner = this;
        command->kind = kind;
        command->slot = slot;
        GetViewportRect(kind, slot, command->rect);
        m_movie->DrawRegion(context, DrawDirectCallback, command, nullptr, nullptr, 0, 0, nullptr);
    }
}

void TextDrawMulti::InvalidateEntries() {
    if (m_movie) {
        // Initialize must have succeeded when count is nonzero.
        for (unsigned int group = 0; group < 6; ++group) {
            for (unsigned int i = 0; i < m_count; ++i) {
                m_params[group][i].param.m_changeMask40 = 0xff;
                m_params[group][i].m_unknown70 = 0;
            }
        }
    }
}

void TextDrawMulti::RefreshEntry(unsigned int kind, unsigned int slot) {
    if (m_movie) {
        m_monitor.Lock();
        if (ApplyEntryParameters(kind, slot)) {
            m_movie->interface->advance(m_movie);
        }
        m_monitor.Unlock();
    }
}

int TextDrawMulti::ApplyEntryParameters(unsigned int kind, unsigned int slot) {
    // RefreshEntry holds the Monitor and requires a live movie. Entry/grid
    // accesses retain the initialized kind/slot and configured-cache preconditions.
    Entry* entry = &m_params[kind][slot];
    TextParam& param = entry->param;
    unsigned int mask = 0xff;
    if (m_movie && entry->m_index64 >= 0) {
        mask = entry->m_unknown68 ? 0xe6 : 0xee;
    } else if (entry->m_unknown6c) {
        mask = 0xef;
        const float previous_x = entry->m_unknown80.z;
        const float previous_y = entry->m_unknown80.w;
        if ((previous_x == param.m_unknown08 ||
             (previous_x >= 0.0f && previous_x + param.m_width10 < 1280.0f)) &&
            (previous_y == param.m_unknown0c ||
             (previous_y >= 0.0f && previous_y + param.m_height14 < 720.0f))) {
            mask = 0xee;
        }
    }

    if (!(param.m_changeMask40 & mask)) {
        if (entry->m_unknown6c && (param.m_changeMask40 & 1)) {
            UpdateEntryBounds(kind, slot);
        }
        return 0;
    }

    TextParam saved = param;
    OggyUiNumberPrefix values[16];
    values[0].type = 4;
    values[0].number = static_cast<double>(static_cast<float>(kind) + 0.5f);
    values[1].type = 4;
    values[1].number = static_cast<double>(static_cast<float>(slot) + 0.5f);
    if (m_movie && entry->m_index64 >= 0) {
        float x, y;
        GetCachePosition(kind, slot, x, y);
        param.SetFloat08(param.m_unknown08 + x);
        param.SetFloat0c(param.m_unknown0c + y);
        if (m_movie && m_params[kind][slot].m_index64 >= 0 &&
            m_params[kind][slot].m_unknown68) {
            param.SetFloat1c(entry->m_scale48 * 0.75f);
            param.SetFloat20(0.75f);
        } else {
            param.SetFloat1c(param.m_unknown1c * entry->m_scale48);
        }
        param.SetFloat24(1.0f);
    } else {
        param.SetFloat1c(param.m_unknown1c * entry->m_scale48);
        if (m_params[kind][slot].m_unknown6c) param.SetFloat24(1.0f);
    }

    // The native caller clears these thirteen slots, leaving the two leading
    // numeric arguments and final numeric argument separately initialized.
    std::memset(values + 2, 0, 13 * sizeof(values[0]));
    values[2].type = 4;
    values[2].number = static_cast<double>(param.m_unknown08);
    values[3].type = 4;
    values[3].number = static_cast<double>(param.m_unknown0c);
    values[4].type = 4;
    values[4].number = static_cast<double>(param.m_width10);
    values[5].type = 4;
    values[5].number = static_cast<double>(param.m_height14);
    values[6].type = 4;
    values[6].number = static_cast<double>(param.m_unknown18);
    values[7].type = 4;
    values[7].number = static_cast<double>(param.m_unknown1c);
    values[8].type = 4;
    values[8].number = static_cast<double>(param.m_unknown20);
    values[9].type = 4;
    values[9].number = static_cast<double>(param.m_unknown24);
    values[10].type = 4;
    values[10].number = param.m_unknown28 == 0 ? -1.0 :
                           param.m_unknown28 == 2 ? 1.0 : 0.0;
    values[11].type = 4;
    values[11].number = param.m_unknown2c == 0 ? -1.0 :
                           param.m_unknown2c == 2 ? 1.0 : 0.0;
    values[12].type = 3;
    values[12].word = param.m_unknown30;
    values[13].type = 4;
    const unsigned int rgb = (param.m_color34.GetR() << 16) |
                              (param.m_color34.GetG() << 8) | param.m_color34.GetB();
    values[13].number = static_cast<double>(static_cast<float>(rgb));
    values[14].type = 3;
    values[14].word = param.m_unknown38;
    const int language = sub_1402b9920();
    const float base = language == 8 || language == 9 || language == 10 ? -6.0f : 2.0f;
    values[15].type = 4;
    values[15].number = static_cast<double>(base + param.m_unknown3c);
    const std::uintptr_t setup = entry->m_unknown74 ? m_setupTextL2 : m_setupTextL;
    m_movie->interface->set_member(m_movie, setup, nullptr, 16, values);
    OggyUiNumberPrefix result;
    m_movie->interface->set_member(m_movie, m_getTextWidth, &result, 2, values);
    entry->m_unknown4c = static_cast<float>(result.number);
    m_movie->interface->set_member(m_movie, m_getTextHeight, &result, 2, values);
    entry->m_unknown50 = static_cast<float>(result.number);
    if (entry->m_unknown90 == 1) {
        entry->m_unknown4c += 10.0f;
        entry->m_unknown50 += 10.0f;
    }

    if (m_movie && m_params[kind][slot].m_index64 >= 0) {
        UpdateEntryBounds(kind, slot);
        param.CopyChangedFrom(saved);
        int left = 0, top = 0;
        unsigned int width = 32, height = 32;
        const int index = m_params[kind][slot].m_index64;
        if (index >= 0) {
            const unsigned int in_page = static_cast<unsigned int>(index) % m_unknown18;
            const unsigned int rows = m_unknown0c / m_unknown14;
            left = m_unknown10 * (in_page / rows);
            top = m_unknown14 * (in_page % rows);
            width = m_unknown10;
            height = m_unknown14;
        }
        const int right = left + width;
        const int bottom = top + height;
        if (entry->m_rect54.value0 < left) entry->m_rect54.value0 = left;
        if (entry->m_rect54.value4 < top) entry->m_rect54.value4 = top;
        if (entry->m_rect54.value8 > right) entry->m_rect54.value8 = right;
        if (entry->m_rect54.valuec > bottom) entry->m_rect54.valuec = bottom;
    } else {
        param.CopyChangedFrom(saved);
        UpdateEntryBounds(kind, slot);
    }
    entry->m_unknown70 = 0;
    param.m_changeMask40 = 0;
    return 1;
}

void TextDrawMulti::UpdateEntryBounds(unsigned int kind, unsigned int slot) {
    // Initialize succeeded; kind < 6 and slot < m_count.
    Entry* entry = &m_params[kind][slot];
    const TextParam& param = entry->param;
    const float width = entry->m_unknown4c * param.m_unknown1c;
    const float height = entry->m_unknown50 * param.m_unknown20;
    const float origin_x = param.m_unknown08;
    const float origin_y = param.m_unknown0c;
    float left = origin_x;
    float top = origin_y;
    if (param.m_unknown28 == 1) left += (param.m_width10 - width) * 0.5f;
    else if (param.m_unknown28 == 2) left += param.m_width10 - width;
    if (param.m_unknown2c == 1) top += (param.m_height14 - height) * 0.5f;
    else if (param.m_unknown2c == 2) top += param.m_height14 - height;
    const float right = left + width;
    const float bottom = top + height;
    const float angle = param.m_unknown18 * 0.01745329238474369f;
    const float sine = std::sin(angle);
    const float cosine = std::cos(angle);
    const float corners[4][2] = {
        {left, top}, {left, bottom}, {right, top}, {right, bottom}
    };
    float min_x = 0.0f, max_x = 0.0f, min_y = 0.0f, max_y = 0.0f;
    for (unsigned int i = 0; i < 4; ++i) {
        const float x = corners[i][0] - origin_x;
        const float y = corners[i][1] - origin_y;
        const float rotated_x = x * cosine - y * sine + origin_x;
        const float rotated_y = x * sine + y * cosine + origin_y;
        if (!i) {
            min_x = max_x = rotated_x;
            min_y = max_y = rotated_y;
        } else {
            if (rotated_x < min_x) min_x = rotated_x;
            else if (rotated_x > max_x) max_x = rotated_x;
            if (rotated_y < min_y) min_y = rotated_y;
            else if (rotated_y > max_y) max_y = rotated_y;
        }
    }
    entry->m_rect54.value0 = (std::min)((std::max)(static_cast<int>(min_x - 4.0f), 0), 1280);
    entry->m_rect54.value4 = (std::min)((std::max)(static_cast<int>(min_y - 4.0f), 0), 720);
    entry->m_rect54.value8 = (std::min)((std::max)(static_cast<int>(max_x + 4.0f), 0), 1280);
    entry->m_rect54.valuec = (std::min)((std::max)(static_cast<int>(max_y + 4.0f), 0), 720);
}

void TextDrawMulti::SetHtmlText(unsigned int kind, unsigned int slot,
                                const wchar_t* text) {
    // Initialize and movie creation succeeded; kind < 6 and slot < m_count.
    if (!text) {
        text = g_14148e458;
    }
    Entry* entry = &m_params[kind][slot];
    if (entry->m_unknown78 != entry->m_unknown7c) {
        entry->m_unknown7c = entry->m_unknown78;
    }
    OggyUiNumberPrefix values[3];
    values[0].type = 4;
    values[0].number = static_cast<double>(static_cast<float>(kind) + 0.5f);
    values[1].type = 4;
    values[1].number = static_cast<double>(static_cast<float>(slot) + 0.5f);
    values[2].type = 6;
    values[2].length = static_cast<int>(std::wcslen(text));
    {
        // Local ownership only; no middleware value lifetime is inferred.
        struct TextBuffer {
            wchar_t* data;
            ~TextBuffer() { HeapFree(data); }
        } buffer = {XG_NEW wchar_t[values[2].length + 1]};
        // Native copies exactly this length and writes no terminator.
        std::memcpy(buffer.data, text,
                    static_cast<std::size_t>(values[2].length) * sizeof(wchar_t));
        values[2].wide_string = buffer.data;
        m_movie->interface->set_member(m_movie, m_setHtmlText, nullptr, 3, values);
    }
    m_params[kind][slot].param.m_changeMask40 = 0xff;
    entry->m_unknown70 = 0;
    RefreshEntry(kind, slot);
}

void TextDrawMulti::SetHtmlTextWithDefaultScale(unsigned int kind, unsigned int slot,
                                                const wchar_t* text) {
    // Initialize succeeded; kind < 6 and slot < m_count.
    m_params[kind][slot].m_scale48 = 1.0f;
    SetHtmlText(kind, slot, text);
}

void TextDrawMulti::SetHtmlTextFitToWidth(unsigned int kind, unsigned int slot,
                                         const wchar_t* text) {
    // Initialize succeeded; kind < 6 and slot < m_count, as in SetHtmlText.
    m_params[kind][slot].m_scale48 = 1.0f;
    if (!text) {
        m_params[kind][slot].m_scale48 = 1.0f;
        SetHtmlText(kind, slot, text);
        return;
    }

    const std::size_t length = std::wcslen(text);
    const float available_width = m_params[kind][slot].param.m_width10;
    std::vector<std::size_t> line_starts;
    const wchar_t* current = text;
    do {
        line_starts.push_back(static_cast<std::size_t>(current - text));
        current = std::wcsstr(current, L"<br>");
        if (current) current += 4;
    } while (current);

    float scale = 1.0f;
    std::vector<std::pair<std::size_t, std::size_t>> image_widths;
    for (unsigned int line_index = 0; line_index < line_starts.size(); ++line_index) {
        const std::size_t start = line_starts[line_index];
        const unsigned int next_line = line_index + 1;
        const std::size_t count = next_line < line_starts.size()
            ? line_starts[next_line] - start - 4 : length - start;
        if (!count) continue;

        std::wstring line(text + start, count);
        unsigned int image_width = 0;
        std::size_t cursor = 0;
        while (cursor < count) {
            const std::size_t image = line.find(L"<img", cursor);
            if (image == std::wstring::npos) break;
            std::size_t position = image + 4;
            const std::size_t end = line.find(L">", position);
            if (end == std::wstring::npos) break;
            std::size_t remaining = end - position;
            std::pair<std::size_t, std::size_t> range;
            const wchar_t* markers[] = {L"width", L"=", L"\""};
            unsigned int marker = 0;
            for (; marker < 3; ++marker) {
                const std::size_t found = line.find(markers[marker], position);
                if (found == std::wstring::npos || remaining < found - position) break;
                remaining -= found - position;
                if (!remaining) break;
                position = found + std::wcslen(markers[marker]);
            }
            if (marker == 3 && position != std::wstring::npos) {
                range.first = position;
                const std::size_t quote = line.find(L"\"", position);
                if (quote != std::wstring::npos && quote - position <= remaining) {
                    range.second = quote - position;
                    std::wstring width = line.substr(range.first, range.second);
                    char buffer[32];
                    sub_1402ab850(buffer, 32, width.c_str(), 0);
                    image_width += std::atoi(buffer);
                    range.first += start;
                    image_widths.push_back(range);
                }
            }
            cursor = end + 1;
        }

        SetHtmlText(kind, slot, line.c_str());
        const float measured_width = m_params[kind][slot].m_unknown4c;
        const float excess = measured_width - available_width;
        if (excess > 0.0f) {
            const float text_width = measured_width - static_cast<float>(image_width);
            if (text_width > excess) {
                scale = (std::min)(scale, (text_width - excess) / text_width);
            } else {
                m_params[kind][slot].m_scale48 = 1.0f;
                SetHtmlText(kind, slot, text);
                return;
            }
        }
    }

    const float image_scale = 1.0f / scale;
    std::wstring output;
    unsigned int copied = 0;
    for (unsigned int i = 0; i < image_widths.size(); ++i) {
        const auto& range = image_widths[i];
        output.append(std::wstring(text), copied, range.first - copied);
        copied = static_cast<unsigned int>(range.first + range.second);
        std::wstring width = std::wstring(text).substr(range.first, range.second);
        char buffer[32];
        sub_1402ab850(buffer, 32, width.c_str(), 0);
        const unsigned int original_width = std::atoi(buffer);
        const long long adjusted_width = static_cast<long long>(
            static_cast<float>(original_width) * image_scale + 0.5f);
        wchar_t formatted[32];
        sub_1401be840(formatted, 32, L"%d", adjusted_width);
        output.append(formatted);
    }
    if (copied < length) output.append(text + copied);
    m_params[kind][slot].m_scale48 = scale;
    SetHtmlText(kind, slot, output.c_str());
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
    static_assert(offsetof(TextDrawManager, m_slotUse) == 0x110, "slot-use bitmap");
    static_assert(offsetof(TextDrawManager, m_monitor) == 0x1a0, "outer Monitor");
    static_assert(offsetof(TextDrawManager, m_maximum) == 0x1c8, "first control");
    static_assert(offsetof(TextDrawManager, m_optional) == 0x1cc, "second control");
    // The text TU can inline construction while retaining a callable copy.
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
    std::memset(m_slotUse, 0, sizeof(m_slotUse));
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

void TextDrawManager::InvalidateEntries() {
    m_multi.InvalidateEntries();
}

void DestroySharedTextDrawResource() {
    if (g_141582dc0) {
        delete g_141582dc0;
        g_141582dc0 = nullptr;
    }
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
