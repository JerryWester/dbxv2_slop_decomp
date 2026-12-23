#pragma once
#include "Game/Common/Message/TextDrawMulti.h"

namespace XG { namespace Game { namespace Common { namespace Message {

// No-base RTTI and the shared factory establish a 0x1d0-byte allocation.
// Bitmap ownership follows the reviewed Manager-relative accesses; the
// original Multi boundary remains an inference rather than constructor proof.
class TextDrawManager {
    // Original access is unknown; handle release uses the bitmap and Monitor.
    friend class TextDraw;
public:
    TextDrawManager();
    virtual ~TextDrawManager();
    void Reset();
    void InvalidateEntries();
    // Behavior-derived name; the meaning of either control remains unknown.
    void UpdateSettings(unsigned int maximum, unsigned int optional);

private:
    // Inferred inline helpers of the slot bitmap; both take the Monitor.
    unsigned int UseSlot(unsigned int kind);
    void FreeSlot(unsigned int kind, unsigned int slot);

    TextDrawMulti m_multi;       // +0x008; modeled prefix ends at +0x110.
    unsigned int m_slotUse[6][6]; // +0x110: six kinds, 192 slot bits per kind.
    Monitor m_monitor;          // +0x1a0
    unsigned int m_maximum;     // +0x1c8
    unsigned int m_optional;    // +0x1cc
};

static_assert(sizeof(TextDrawManager) == 0x1d0, "shared factory allocation");
extern TextDrawManager* g_141582dc8;
// Original unexported enclosing names/prototypes remain provisional.
void ReloadSharedTextDrawManager();
void DestroySharedTextDrawManager();
TextDrawManager* GetSharedTextDrawManager();

}}}}  // namespace XG::Game::Common::Message
