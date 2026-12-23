#pragma once
#include "Eva/Sfix.h"

namespace XG { namespace Eva { struct EmColor32; }}

namespace XG { namespace Game { namespace Sprite {
// Standalone 0x48-byte object (RTTI has no base classes). Resources are only
// referenced here; the reviewed destructor clears both pointers. Names are
// inferred. The provider/node interfaces remain opaque.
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
    int IsRunning() const;  // 0x1402a6bb0, folded getter
    int IsVisible() const;  // 0x1402b53c0, folded getter
    void* GetProvider() const;   // 0x1402510f0, folded getter
    void* GetAuxiliary() const;  // 0x140361260, folded getter
    void SetVisible(int visible);
    void SetFrame(float frame);
    void SetFrameDelta(float delta);
    void Bind(void* provider, void* auxiliary);
    void UpdateFrame();
    void SetPaused(int paused);
    void ApplyFrame(void* node, int channel, Fix frame, int recursive, Fix boundary);
    // Queued drawing clones the node and transfers it to System; direct drawing
    // uses the provider node. Position points to xyz; node parameters/context
    // retain the reviewed opaque slot contracts.
    void Draw(int index, float frame, float channel3Frame, float channel1Frame,
              float channel0Frame, float rotate, float scaleX, float scaleY,
              float transScaleX, float transScaleY, float alpha,
              const void* nodeParameters, const float* position,
              const Eva::EmColor32* fade, int flags, void* context);
    void DrawSimple(int index, float frame, const float* position, float alpha,
                    float rotate, float scaleX, float scaleY,
                    float transScaleX, float transScaleY, void* context,
                    float channel3Frame, float channel1Frame, float channel0Frame,
                    const Eva::EmColor32* fade, int flags);

private:
    // GUESS: name; only its expansion in Draw is known.
    void ApplyFrames(void* node, Fix frame, Fix channel3, Fix channel1, Fix channel0);

    Fix m_frame_offset;        // +0x08
    void* m_provider;           // +0x10; only slots 4/7/10 are used by reviewed callers
    void* m_auxiliary;          // +0x18
    int m_running;             // +0x20
    int m_visible;             // +0x24
    int m_flags;               // +0x28
    int m_padding2c;           // +0x2c, not initialized by the reviewed constructor
    Fix m_frame;               // +0x30
    float m_frame_delta;       // +0x38; negative selects frame delta * 60
    float m_rate;              // +0x3c
    Fix m_boundary;            // +0x40
};
static_assert(sizeof(Sprite) == 0x48, "native allocation extent");
}}}
