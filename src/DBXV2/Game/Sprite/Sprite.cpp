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
static inline Eva::EmSpriteAccum* drawAccumulator(void* node) {
    invoke<void, 43>(node, 0x20000u, 1);
    return invoke<Eva::EmSpriteAccum*, 21>(node);
}
void Sprite::Draw(int index, float frame, float channel3Frame, float channel1Frame,
                  float channel0Frame, float rotate, float scaleX, float scaleY,
                  float transScaleX, float transScaleY, float alpha,
                  const void* nodeParameters, const float* position,
                  const Eva::EmColor32* fade, int flags, void* context) {
    if (m_visible == 0) return;
    void* node = invoke<void*, 4>(m_provider, index);
    if (context == nullptr) node = invoke<void*, 1>(node);
    drawAccumulator(node)->SetScale(scaleX, scaleY);
    drawAccumulator(node)->SetTransScale(transScaleX, transScaleY);
    drawAccumulator(node)->SetRotate(rotate);
    if (position != nullptr) {
        Eva::EmSpriteAccum* accum = drawAccumulator(node);
        Eva::EMS_VALUE value;
        value.vectors[0] = Eva::EmVector(position[0], position[1], position[2], 1.0f);
        value.vectors[1] = Eva::EmVector(0.0f, 0.0f, 0.0f, 0.0f);
        accum->SetTrans(&value.trans);
    }
    Fix baseFrame = Fix::FromRaw(static_cast<Fix::Value>(frame * 4294967296.0f));
    Fix override3 = Fix::FromRaw(static_cast<Fix::Value>(channel3Frame * 4294967296.0f));
    Fix override1 = Fix::FromRaw(static_cast<Fix::Value>(channel1Frame * 4294967296.0f));
    Fix override0 = Fix::FromRaw(static_cast<Fix::Value>(channel0Frame * 4294967296.0f));
    for (int channel = 0; channel < 9; ++channel) {
        Fix selected = Fix::FromRaw(baseFrame.value < 0 ? m_frame.value : baseFrame.value) - m_frame_offset;
        switch (channel) {
        case 0:
            if (override0.value >= 0) selected = override0 - Fix::FromInt(1);
            break;
        case 1:
            if (override1.value >= 0) selected = override1 - Fix::FromInt(1);
            break;
        case 3:
            if (override3.value >= 0) selected = override3 - Fix::FromInt(1);
            break;
        }
        ApplyFrame(node, channel, selected, 1, m_boundary);
    }
    if (nodeParameters != nullptr) invoke<void, 26>(node, nodeParameters);
    drawAccumulator(node)->SetColor(1.0f, 1.0f, 1.0f, alpha);
    if (fade != nullptr) drawAccumulator(node)->SetFade(*fade);
    invoke<void, 3>(node);
    if (context != nullptr) {
        invoke<void, 4>(node, context);
        if (nodeParameters != nullptr) invoke<void, 10>(m_provider, m_auxiliary);
    } else {
        System::QueueNode(static_cast<Eva::IEmSpriteNode*>(node));
    }
}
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
