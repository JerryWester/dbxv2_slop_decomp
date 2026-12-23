#include "Game/Demo/CamEffect.h"

#include "Eva/EmCamera.h"
#include "Game/Demo/Actor.h"

namespace XG {
namespace Game {
namespace Battle {
void MatrixFromQuat(Eva::EmMatrix* out, const Eva::EmQuat* q);  // 0x140096e50
namespace Shot {
void BuildQuatFromEuler(Eva::EmQuat* outQuat, float rx, float ry, float rz);  // 0x140252400
}
}  // namespace Battle

namespace Demo {

// Views of the system and the player, for the actors of the cutscene.
struct CamEffectPlayer {
    unsigned char m_pad00[0x98];
    Actor* m_actors;
};
struct CamEffectSystem {
    Actor* GetActors() const { return m_player != nullptr ? m_player->m_actors : nullptr; }

    unsigned char m_pad00[0x18];
    CamEffectPlayer* m_player;
};
extern CamEffectSystem* g_1415681e0;

// The point a movement has reached.
inline void Interpolate(Eva::EmVector& out, const Eva::EmVector& from, Eva::EmVector to, float ratio) {
    to.v = _mm_sub_ps(to.v, from.v);
    to.v = _mm_mul_ps(to.v, _mm_set1_ps(ratio));
    out.v = _mm_add_ps(to.v, from.v);
}

inline float Lerp(float from, float to, float ratio) { return (to - from) * ratio + from; }

inline float ToRadians(float degrees) { return degrees * 0.0174532924f; }

inline float Clamp(float value, float least, float most) {
    return value < least ? least : (most < value ? most : value);
}

inline void MakeRotation(Eva::EmMatrix& matrix, float x, float y) {
    Eva::EmQuat turn;
    Battle::Shot::BuildQuatFromEuler(&turn, x, y, 0.0f);
    Battle::MatrixFromQuat(&matrix, &turn);
}

// The point at a distance from another one, turned around it.
inline void TurnAround(Eva::EmVector& position, const Eva::EmVector& center, float x, float y, float distance) {
    const __m128 middle = center.v;
    position = Eva::EmMathConst::vW;
    const float depth = Clamp(distance, 0.001f, 65535.0f);
    Eva::EmMatrix matrix;
    MakeRotation(matrix, x, y);
    const __m128 turned = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(position.y), matrix.r[1]),
                                                _mm_mul_ps(_mm_set1_ps(position.x), matrix.r[0])),
                                     _mm_mul_ps(_mm_set1_ps(depth), matrix.r[2]));
    position.v = _mm_add_ps(turned, middle);
}

CamEffectActLookP2P::CamEffectActLookP2P()
    : m_actor(0), m_node(0), m_frames(0.0f), m_elapsed(0.0f), m_isFromStart(0) {}

CamEffectActLookRotXY::CamEffectActLookRotXY()
    : m_actor(0), m_node(0), m_fromX(0.0f), m_toX(0.0f), m_fromY(0.0f), m_toY(0.0f), m_fromDistance(0.0f),
      m_toDistance(0.0f), m_frames(0.0f), m_elapsed(0.0f), m_isFromStart(0) {}

CamEffectMoveP2P::CamEffectMoveP2P() : m_frames(0.0f), m_elapsed(0.0f), m_isFromStart(0) {}

int CamEffectActLookP2P::Update(Eva::EmCamera* camera, float seconds) {
    if (camera == nullptr || m_frames <= 0.0f) {
        return 0;
    }
    const float ratio = m_elapsed / m_frames;
    Actor* actors = g_1415681e0->GetActors();
    Eva::EmVector position;
    Eva::EmVector interest;
    if (m_isFromStart != 0) {
        Interpolate(position, m_startPosition, m_to, ratio);
        const Eva::EmVector node = actors->GetNodePosition(m_actor, m_node);
        Interpolate(interest, m_startInterest, node, ratio);
    } else {
        Interpolate(position, m_from, m_to, ratio);
        interest = actors->GetNodePosition(m_actor, m_node);
    }
    camera->SetPosition(position);
    camera->SetInterest(interest);
    if (m_elapsed >= m_frames) {
        return 0;
    }
    m_elapsed = Clamp(m_elapsed + seconds * 60.0f, 0.0f, m_frames);
    return 1;
}

int CamEffectActLookRotXY::Update(Eva::EmCamera* camera, float seconds) {
    if (camera == nullptr || m_frames <= 0.0f) {
        return 0;
    }
    const float ratio = m_elapsed / m_frames;
    Actor* actors = g_1415681e0->GetActors();
    Eva::EmVector position;
    Eva::EmVector interest;
    if (m_isFromStart != 0) {
        const float x = ToRadians(m_toX);
        const float y = ToRadians(m_toY);
        const float distance = m_toDistance;
        {
            const Eva::EmVector node = actors->GetNodePosition(m_actor, m_node);
            Interpolate(interest, m_startInterest, node, ratio);
        }
        TurnAround(position, interest, x, y, distance);
        Interpolate(position, m_startPosition, position, ratio);
    } else {
        const float x = ToRadians(Lerp(m_fromX, m_toX, ratio));
        const float y = ToRadians(Lerp(m_fromY, m_toY, ratio));
        const float distance = Lerp(m_fromDistance, m_toDistance, ratio);
        interest = actors->GetNodePosition(m_actor, m_node);
        TurnAround(position, interest, x, y, distance);
    }
    camera->SetPosition(position);
    camera->SetInterest(interest);
    if (m_elapsed >= m_frames) {
        return 0;
    }
    m_elapsed = Clamp(m_elapsed + seconds * 60.0f, 0.0f, m_frames);
    return 1;
}

int CamEffectMoveP2P::Update(Eva::EmCamera* camera, float seconds) {
    if (camera == nullptr || m_frames <= 0.0f) {
        return 0;
    }
    const float ratio = m_elapsed / m_frames;
    Eva::EmVector position;
    Eva::EmVector interest;
    if (m_isFromStart != 0) {
        Interpolate(position, m_startPosition, m_to, ratio);
        Interpolate(interest, m_startInterest, m_toInterest, ratio);
    } else {
        Interpolate(position, m_from, m_to, ratio);
        Interpolate(interest, m_fromInterest, m_toInterest, ratio);
    }
    camera->SetPosition(position);
    camera->SetInterest(interest);
    if (m_elapsed >= m_frames) {
        return 0;
    }
    m_elapsed = Clamp(m_elapsed + seconds * 60.0f, 0.0f, m_frames);
    return 1;
}

}  // namespace Demo
}  // namespace Game
}  // namespace XG
