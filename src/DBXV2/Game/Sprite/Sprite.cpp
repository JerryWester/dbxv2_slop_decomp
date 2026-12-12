#include "Game/Sprite/Sprite.h"
#include "Game/Sprite/System.h"
#include "Eva/EmSprite.h"
#include "XG/Heap.h"
#include <cstddef>

namespace XG { namespace Game { namespace Sprite {
// Only the called entries are modeled; no unreviewed virtual signatures or
// dummy abstract interface is introduced. Provider/node class ownership and
// the rest of their vtables still require their own interface review.
template <class R, std::size_t Slot, class... A>
static inline R invoke(void* object, A... args) {
    typedef R (__fastcall* Function)(void*, A...);
    void** table = *static_cast<void***>(object);
    return reinterpret_cast<Function>(table[Slot])(object, args...);
}
struct FrameInfoView { unsigned char unknown[0x20]; int frames; };
template <std::size_t N>
static inline bool sameName(const char* name, const char (&literal)[N]) {
    for (std::size_t i = 0; i != N; ++i) if (name[i] != literal[i]) return false;
    return true;
}
Sprite::Sprite()
    : m_frame_offset(Fix::FromInt(1)), m_provider(nullptr), m_auxiliary(nullptr),
      m_running(0), m_visible(1), m_flags(0), m_frame(Fix::FromInt(0)),
      m_frame_delta(-1.0f), m_rate(1.0f), m_boundary(Fix::FromInt(0)) {}
inline Sprite::~Sprite() { m_provider = nullptr; m_auxiliary = nullptr; }
static inline float frameFloat(const Sprite::Fix& frame) {
    Sprite::Fix::Value value = frame.value;
    return static_cast<float>(value & 0xffffffff) * (1.0f / 4294967296.0f) +
           static_cast<float>(value >> 32);
}
float Sprite::GetFrameFloat() const { return frameFloat(m_frame); }
Sprite::Fix Sprite::GetFrameFix() const { return m_frame; }
void* Sprite::GetNode(int index) const {
    if (m_provider == nullptr) return nullptr;
    return invoke<void*, 4>(m_provider, index);
}
unsigned int Sprite::GetNodeCount() const {
    if (m_provider == nullptr) return 0;
    return invoke<unsigned int, 7>(m_provider);
}
int Sprite::IsFinishedNode(void* node, float frame) const {
    if (frame < 0.0f) frame = frameFloat(m_frame);
    void* animation = invoke<void*, 20>(node);
    if (animation != nullptr) {
        const FrameInfoView* info = invoke<const FrameInfoView*, 21>(animation);
        if (frame < static_cast<float>(info->frames)) return 0;
    }
    void* child = invoke<void*, 10>(node, 0);
    if (child != nullptr && !IsFinishedNode(child, frame)) return 0;
    void* sibling = invoke<void*, 16>(node);
    if (sibling != nullptr && !IsFinishedNode(sibling, frame)) return 0;
    return 1;
}
int Sprite::IsFinished(int index, float frame) const {
    return IsFinishedNode(invoke<void*, 4>(m_provider, index), frame);
}
void Sprite::SetVisible(int visible) { m_visible = visible; }
void Sprite::SetFrame(float frame) { m_frame.value = static_cast<Fix::Value>(frame * 4294967296.0f); }
void Sprite::SetFrameDelta(float delta) { m_frame_delta = delta; }
void Sprite::Bind(void* provider, void* auxiliary) {
    m_auxiliary = auxiliary;
    m_provider = provider;
}
void Sprite::UpdateFrame() {
    if (m_provider != nullptr && m_running != 0)
        m_frame = sub_140366050(m_frame, -1.0f, m_frame_delta, Fix::FromInt(-1), 1, m_rate);
}
void Sprite::SetPaused(int paused) { m_running = paused == 0; }
void Sprite::DrawSimple(int index, float frame, const float* position, float alpha,
                        float rotate, float scaleX, float scaleY,
                        float transScaleX, float transScaleY, void* context,
                        float channel3Frame, float channel1Frame, float channel0Frame,
                        const Eva::EmColor32* fade, int flags) {
    Draw(index, frame, channel3Frame, channel1Frame, channel0Frame,
         rotate, scaleX, scaleY, transScaleX, transScaleY, alpha,
         nullptr, position, fade, flags, context);
}
void Sprite::ApplyFrame(void* node, int channel, Fix frame, int recursive, Fix boundary) {
    if (node == nullptr) return;
    void* animation = invoke<void*, 19>(node);
    if (animation != nullptr) {
        Eva::EmSpriteControl* control = invoke<Eva::EmSpriteControl*, 8>(animation, channel);
        Fix value = frame;
        Fix one = Fix::FromInt(1);
        if (channel == 3) {
            if (sameName(invoke<const char*, 23>(node), "btn2") ||
                sameName(invoke<const char*, 23>(node), "btn22")) value = boundary - one;
        }
        if (control->GetFrameCountFix().value < value.value && !control->IsLoop())
            value = control->GetFrameCountFix() - one;
        control->SetFrameFix(value);
    }
    if (recursive != 0) {
        ApplyFrame(invoke<void*, 9>(node, 0), channel, frame, recursive, boundary);
        ApplyFrame(invoke<void*, 15>(node), channel, frame, recursive, boundary);
    }
}
}}}
