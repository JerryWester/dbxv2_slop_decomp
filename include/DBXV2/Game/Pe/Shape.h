#pragma once
#include "Eva/EmDrawContext.h"
#include "Eva/EmMath.h"
#include "Eva/EmRandom.h"
#include "Game/Pe/EffectData.h"
#include "Game/Vfx/Effect.h"
#include "PostFx/PostFxState.h"

namespace XG {
namespace Game {
namespace Pe {

class Actor;
typedef Vfx::EffectSfix32 FrameTime;  // 16.16 frames

// A ring or a wave that shows the screen behind it distorted. GUESS: names.
class Shape {
public:
    Shape();
    ~Shape();                                                // empty, folded
    void Reset();                                            // folded
    void Start(const ShapeData* data, unsigned int sampler);  // 0x14079a810
    int IsStarted() const { return m_data != nullptr; }
    void SetActor(Actor* actor) { m_actor = actor; }
    void Draw(Eva::EmDrawContext* context);
    void Update(const FrameTime& step);

private:
    void DrawWave(Eva::EmDrawContext* context);
    Eva::EmVector GetWave(const Eva::EmVector& position, const Eva::EmVector& center, const Eva::EmVector& front) const;
    void DrawRing(Eva::EmDrawContext* context, float inner, float outer, float inner_shift, float outer_shift);
    void ApplyStates(Eva::EmDrawContext* context);
    void InterpolateWave(const FrameTime& time);
    void InterpolateRing(const FrameTime& time);

    const ShapeData* m_data;  // 0x00
    unsigned int m_sampler;   // 0x08
    Actor* m_actor;           // 0x10
    FrameTime m_time;         // 0x18
    float m_radius;           // 0x1c
    Eva::EmColor m_color;     // 0x20
    float m_params[8];        // 0x30 meaning depends on the type
};
static_assert(sizeof(Shape) == 0x50, "Pe::Shape size");

// Particles that are handed to YEBIS as light sources. GUESS: names.
class Emitter {
public:
    Emitter();
    ~Emitter();  // 0x14079ba60
    int IsStarted() const { return m_data != nullptr; }
    void SetActor(Actor* actor) { m_actor = actor; }
    void Emit();
    void Reset();
    void Start(const EmitterData* data);
    void Draw(Eva::EmDrawContext* context);
    void Update(const FrameTime& step);

private:
    struct Particle {
        Particle() : time(0), velocity(Eva::EmMathConst::vZero), position(Eva::EmMathConst::vW) {}
        FrameTime time;                 // 0x00
        Eva::EmVector velocity;         // 0x10
        Eva::EmVector position;         // 0x20 relative to the actor
        PostFx::PostFxData_Yebis data;  // 0x30
    };

    Particle* Allocate() {
        if (m_particles == nullptr || m_count >= m_capacity) {
            return nullptr;
        }
        Particle* particle = &m_particles[m_next++];
        if (m_next >= m_capacity) {
            m_next = 0;
        }
        ++m_count;
        return particle;
    }
    // Counted from the newest one.
    Particle* GetParticle(unsigned short i) {
        unsigned short index;
        if (i >= m_next) {
            index = m_capacity - i - 1 + m_next;
        } else {
            index = m_next - i - 1;
        }
        return &m_particles[index];
    }
    void Interpolate(PostFx::PostFxData_Yebis& data, const FrameTime& time);

    const EmitterData* m_data;   // 0x00
    Actor* m_actor;              // 0x08
    Particle* m_particles;       // 0x10 a ring buffer
    unsigned short m_capacity;   // 0x18
    unsigned short m_next;       // 0x1a
    unsigned short m_count;      // 0x1c
    unsigned short m_new_count;  // 0x1e added since the last update
    Eva::EmRandom m_random;      // 0x20
};

}  // namespace Pe
}  // namespace Game
}  // namespace XG
