#pragma once
#include "Game/Common/Message/TextDrawMulti.h"

namespace XG { namespace Game { namespace Common { namespace Message {

// No-base RTTI and the shared factory establish a 0x1d0-byte allocation.
// The Multi's final extent/block ownership is still provisional.
class TextDrawManager {
public:
    TextDrawManager();
    virtual ~TextDrawManager();
    void Reset();
    // Behavior-derived name; the meaning of either control remains unknown.
    void UpdateSettings(unsigned int maximum, unsigned int optional);

private:
    TextDrawMulti m_multi;       // +0x008; opaque tail may belong to this Manager.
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
