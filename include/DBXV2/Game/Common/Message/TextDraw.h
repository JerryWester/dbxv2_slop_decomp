#pragma once
#include <cstdint>
#include "Game/Common/Message/TextParam.h"

namespace XG { namespace Game { namespace Common { namespace Message {

// No-base RTTI and the lifetime wrapper establish the vptr and parameter member.
// The handle fields extend the reviewed prefix to 0x58; no allocation proves
// the final native extent. Accessors require a live Manager and a valid handle
// (kind < 6, slot < 192) created by its initialized arrays.
class TextDraw {
public:
    TextDraw();
    virtual ~TextDraw();
    TextParam* GetParam();  // 0x14004b9b0, folded getter
    void ReleaseSlot();
    void RefreshParameters();
    float GetEntryFloat50() const;
    float GetEntryFloat48() const;
    float GetEntryFloat4c() const;
    unsigned int GetEntryWord74() const;
    int HasSlot() const;
    void SetHtmlText(const wchar_t* text);
    void ConfigureSlot(unsigned int kind, unsigned int selector, const wchar_t* text,
                         unsigned int requested, unsigned int cache_value,
                         unsigned int fallback_value, unsigned int word74,
                         unsigned int word90);
    void ConfigureText(unsigned int kind, const wchar_t* text,
                         unsigned int requested, unsigned int cache_value,
                         unsigned int fallback_value);
    void ConfigureTextSlot(unsigned int kind, const wchar_t* text,
                             unsigned int requested, unsigned int cache_value,
                             unsigned int fallback_value, unsigned int word74,
                             unsigned int word90);
    // Address-named forwarding only; the argument's meaning is unreviewed.
    void CallCb690(std::uintptr_t argument);
    void CallCce80(std::uintptr_t argument);
    void CallCb5c0();  // 0x1402cb5c0, declaration only

private:
    TextParam m_param;           // +0x08..+0x50
    unsigned int m_kind;        // +0x50: array selector, 6 means no live slot.
    unsigned int m_slot;        // +0x54: index within the selected array.
};

// Behavior-derived names; the original unexported declarations are unknown.
int HasSharedTextDrawManager();

}}}}  // namespace XG::Game::Common::Message
