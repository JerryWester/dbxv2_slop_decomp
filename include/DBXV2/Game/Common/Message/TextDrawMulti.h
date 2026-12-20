#pragma once
// Parse the shared UI view before graphics headers introduce interface macros.
#include "Game/Menu/OggyBase.h"
#include "Game/Common/Message/TextDrawCache.h"
#include "Game/Common/Message/TextParam.h"
#include <cstdint>

namespace XG { namespace Game { namespace Common { namespace Message {

// TextDrawCache is the RTTI-confirmed base. The reviewed prefix ends at 0x108;
// Manager's next member bounds this object at 0x198. Final size is unproven.
// GUESS: reserve the intervening opaque block here until its owner is known.
// Manager clears it through its own receiver at +0x110, so it could instead
// belong to Manager. No Multi method reviewed so far establishes ownership.
// StaffRoll's 0x1f8-byte reservation can include 0x60 bytes of its own members.
class TextDrawMulti : public TextDrawCache {
    // Original visibility unknown; reviewed Manager reset writes this state directly.
    friend class TextDrawManager;
public:
    TextDrawMulti();
    virtual ~TextDrawMulti();
    void Initialize(unsigned int count);
    void Reset();
    void ClearEntries();

private:
    // Inferred name. The fixed destructor iterator and scalar-only TextParam
    // table identify composition rather than an array of polymorphic parameters.
    struct Entry {
        Entry() : m_unknown54() {}
        ~Entry() {}

        TextParam param;
        float m_scale48;
        unsigned int m_unknown4c;
        unsigned int m_unknown50;
        Vector4 m_unknown54;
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
    static_assert(offsetof(Entry, m_unknown54) == 0x54, "zeroed entry block");
    static_assert(offsetof(Entry, m_index64) == 0x64, "pool index offset");

    unsigned int m_count;              // +0x60
    Entry* m_params[6];                 // +0x68
    OggyUiPrefix* m_movie;              // +0x98, released by OggyManager
    Monitor m_monitor;                 // +0xa0
    std::uintptr_t m_createTextArray;   // +0xc8
    std::uintptr_t m_setupTextL;
    std::uintptr_t m_setupTextL2;
    std::uintptr_t m_getTextWidth;
    std::uintptr_t m_getTextHeight;
    std::uintptr_t m_setHtmlText;
    std::uintptr_t m_setVisibleIndex;
    std::uintptr_t m_setFontType;       // +0x100
    unsigned char m_opaque108[0x90];    // GUESS: +0x108..+0x198, ownership unknown
};

inline TextDrawMulti::TextDrawMulti() : m_monitor(0) {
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

}}}}  // namespace XG::Game::Common::Message
