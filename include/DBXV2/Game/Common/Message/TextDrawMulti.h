#pragma once
// Parse the shared UI view before graphics headers introduce interface macros.
#include "Game/Menu/OggyBase.h"
#include "Game/Common/Message/TextDrawCache.h"
#include "Game/Common/Message/TextParam.h"
#include <cstdint>

namespace XG { class OggyPlayer; namespace Eva { class EmCanvas; }}

namespace XG { namespace Game { namespace Common { namespace Message {

// Four signed rectangle words used by viewport scaling. DrawEntry uses
// value8-value0 and valuec-value4 as extents; names retain original byte offsets.
struct TextRect {
    std::int32_t value0;
    std::int32_t value4;
    std::int32_t value8;
    std::int32_t valuec;
};
static_assert(sizeof(TextRect) == 0x10, "four signed rectangle words");

// TextDrawCache is the RTTI-confirmed base. Reviewed Multi state ends at 0x108.
// Known slot-bitmap accesses use the Manager receiver, so that block is modeled
// there. This boundary is inferred from accesses, not proved by an allocation.
// The credits classes reserve the remaining storage independently.
class TextDrawMulti : public TextDrawCache {
    // Original visibility unknown; reviewed Manager reset writes this state directly.
    friend class TextDrawManager;
    // Reviewed handle operations select and release entries directly.
    friend class TextDraw;
public:
    TextDrawMulti();
    virtual ~TextDrawMulti();
    void Initialize(unsigned int count);
    void Reset();
    void ClearEntries();
    void InvalidateEntries();
    void ConfigureEntryCache(unsigned int kind, unsigned int slot,
                              unsigned int requested, unsigned int cache_value,
                              unsigned int fallback_value);
    void RefreshEntry(unsigned int kind, unsigned int slot);
    // GUESS: name. Takes the changed parameters of one entry.
    void SetEntryParam(unsigned int kind, unsigned int slot, const TextParam& param) {
        GetEntry(kind, slot)->param = param;
    }
    // Nonzero after submitting parameters and measuring; cache-only work returns zero.
    int ApplyEntryParameters(unsigned int kind, unsigned int slot);
    // Rotated measured text bounds, expanded four pixels and clamped to the canvas.
    void UpdateEntryBounds(unsigned int kind, unsigned int slot);
    void GetViewportRect(unsigned int kind, unsigned int slot, TextRect& output);
    void GetCachePosition(unsigned int kind, unsigned int slot, float& x, float& y);
    // Behavior-derived name; draws one initialized entry through its existing movie.
    void DrawEntry(unsigned int kind, unsigned int slot, Eva::EmDrawContext* context);
    void SetHtmlText(unsigned int kind, unsigned int slot, const wchar_t* text);
    void SetHtmlTextWithDefaultScale(unsigned int kind, unsigned int slot,
                                     const wchar_t* text);
    // Fits nonempty lines while compensating embedded image width attributes.
    void SetHtmlTextFitToWidth(unsigned int kind, unsigned int slot,
                               const wchar_t* text);
    // Only the fixed borrowed movie slot and four words are established.
    void CallMovieSlot32(unsigned int first, unsigned int second,
                         unsigned int third, unsigned int fourth);

private:
    // Inferred inline setters of one entry.
    void MarkChanged(unsigned int kind, unsigned int slot);
    void SetWord70(unsigned int kind, unsigned int slot, unsigned int value);
    void SetWord74(unsigned int kind, unsigned int slot, unsigned int value);
    void SetWord78(unsigned int kind, unsigned int slot, unsigned int value);
    void SetWord90(unsigned int kind, unsigned int slot, unsigned int value);

    // Observed callback payload; its lifetime belongs to the command service.
    struct DrawTileCommand {
        TextDrawMulti* owner;
        unsigned int kind;
        unsigned int slot;
        TextRect rect;
    };
    static_assert(sizeof(DrawTileCommand) == 0x20, "command storage extent");
    static_assert(offsetof(DrawTileCommand, kind) == 8, "command kind");
    static_assert(offsetof(DrawTileCommand, slot) == 0x0c, "command slot");
    static_assert(offsetof(DrawTileCommand, rect) == 0x10, "command rectangle");
    // Behavior-derived static callback contract; void return is assumed.
    static void DrawTileCallback(void* player, void* payload);
    // Sibling callback adds framework viewport origin before direct drawing.
    static void DrawDirectCallback(void* player, void* payload);

    // Inferred name. The fixed destructor iterator and scalar-only TextParam
    // table identify composition rather than an array of polymorphic parameters.
    struct Entry {
        Entry();
        ~Entry();

        TextParam param;
        float m_scale48;
        float m_unknown4c;
        float m_unknown50;
        TextRect m_rect54;
        int m_index64;
        unsigned int m_unknown68;
        unsigned int m_unknown6c;
        unsigned int m_unknown70;
        unsigned int m_unknown74;
        unsigned int m_unknown78;
        unsigned int m_unknown7c;
        Vector4 m_unknown80;
        unsigned int m_unknown90;
        unsigned int m_unknown94;
    };
    static_assert(sizeof(Entry) == 0x98, "allocation cookie/iterator element stride");
    static_assert(offsetof(Entry, param) == 0, "parameter prefix");
    static_assert(offsetof(Entry, m_rect54) == 0x54, "zeroed entry block");
    static_assert(offsetof(Entry, m_index64) == 0x64, "pool index offset");

    // Initialize succeeded; kind < 6 and slot < m_count (native preconditions).
    Entry* GetEntry(unsigned int kind, unsigned int slot);

    unsigned int m_count;              // +0x60
    Entry* m_params[6];                 // +0x68
    OggyPlayer* m_movie;                // +0x98, released by OggyManager
    Monitor m_monitor;                 // +0xa0
    std::uintptr_t m_createTextArray;   // +0xc8
    std::uintptr_t m_setupTextL;
    std::uintptr_t m_setupTextL2;
    std::uintptr_t m_getTextWidth;
    std::uintptr_t m_getTextHeight;
    std::uintptr_t m_setHtmlText;
    std::uintptr_t m_setVisibleIndex;
    std::uintptr_t m_setFontType;       // +0x100
};

// Behavior-derived free-function contract; original owner/name are unknown.
Eva::EmCanvas* GetTextCanvas(unsigned int page);

}}}}  // namespace XG::Game::Common::Message
