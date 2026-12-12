#pragma once
#include "Eva/Sfix.h"

namespace XG { namespace Game { namespace Sprite {
// Standalone 0x48-byte object (RTTI has no base classes). Resources are only
// referenced here; the reviewed destructor clears both pointers. Names are
// inferred. The render entry points and provider/node interfaces remain opaque.
class Sprite {
public:
    typedef Eva::Sfix<Eva::SfixPolicy64> Fix;
    Sprite();
    virtual ~Sprite();
    float GetFrameFloat() const;
    Fix GetFrameFix() const;
    void* GetNode(int index) const;
    unsigned int GetNodeCount() const;
    int IsFinishedNode(void* node, float frame) const;
    int IsFinished(int index, float frame) const;
    void SetVisible(int visible);
    void SetFrame(float frame);
    void SetLimit(float limit);
    void Bind(void* provider, void* auxiliary);
    void UpdateFrame();
    void SetPaused(int paused);
    void ApplyFrame(void* node, int channel, Fix frame, int recursive, Fix boundary);

private:
    Fix m_frame_offset;        // +0x08
    void* m_provider;           // +0x10; only slots 4/7/10 are used by reviewed callers
    void* m_auxiliary;          // +0x18
    int m_running;             // +0x20
    int m_visible;             // +0x24
    int m_flags;               // +0x28
    int m_padding2c;           // +0x2c, not initialized by the reviewed constructor
    Fix m_frame;               // +0x30
    float m_limit;             // +0x38
    float m_rate;              // +0x3c
    Fix m_boundary;            // +0x40
};
static_assert(sizeof(Sprite) == 0x48, "native allocation extent");
}}}
