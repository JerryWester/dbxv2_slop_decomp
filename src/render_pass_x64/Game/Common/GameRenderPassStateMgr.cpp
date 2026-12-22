// XG::Game::Common::GameRenderPassStateMgr
#include "Game/Common/GameRenderPassStateMgr.h"
#include <math.h>
#include "Eva/EmMath.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {

using Eva::EmVector;

namespace {

inline EmVector scaled(const EmVector& v, float f) {
    EmVector r;
    r.v = _mm_mul_ps(_mm_set_ps1(f), v.v);
    return r;
}

inline void addTo(EmVector& a, const EmVector& b) { a.v = _mm_add_ps(a.v, b.v); }

inline int isInUnitRange(float value) { return value >= 0.0f && value <= 1.0f; }

// Centres the texture coordinates along one axis: a and c are the ends of
// one edge, b and d of the opposite edge. The longer edge maps around 0.5
// and the other keeps its offset from it.
__forceinline void calcTexcoord(DividedScreenRect::Vertex& a, DividedScreenRect::Vertex& b,
                                DividedScreenRect::Vertex& c, DividedScreenRect::Vertex& d, int axis) {
    float pa = a.position[axis];
    float pb = b.position[axis];
    float pc = c.position[axis];
    float pd = d.position[axis];
    float ta, tb, tc, td;
    float first = pc - pa;
    float second = pd - pb;
    if (first > second) {
        float half = first * 0.5f;
        ta = 0.5f - half;
        tc = half + 0.5f;
        tb = ta - (pa - pb);
        td = tc - (pc - pd);
    } else {
        float half = second * 0.5f;
        tb = 0.5f - half;
        td = half + 0.5f;
        ta = tb - (pb - pa);
        tc = td - (pd - pc);
    }
    a.texcoord[axis] = ta;
    c.texcoord[axis] = tc;
    b.texcoord[axis] = tb;
    d.texcoord[axis] = td;
}

// The same, written straight to the vertices. GUESS: retail keeps the values of
// the first rectangle in registers but reads those of the second back.
__forceinline void calcTexcoordDirect(DividedScreenRect::Vertex& a, DividedScreenRect::Vertex& b,
                                      DividedScreenRect::Vertex& c, DividedScreenRect::Vertex& d, int axis) {
    float first = c.position[axis] - a.position[axis];
    float second = d.position[axis] - b.position[axis];
    if (first > second) {
        float half = first * 0.5f;
        float ta = 0.5f - half;
        float tc = half + 0.5f;
        a.texcoord[axis] = ta;
        c.texcoord[axis] = tc;
        b.texcoord[axis] = ta - (a.position[axis] - b.position[axis]);
        d.texcoord[axis] = tc - (c.position[axis] - d.position[axis]);
    } else {
        float half = second * 0.5f;
        float tb = 0.5f - half;
        float td = half + 0.5f;
        a.texcoord[axis] = tb - (b.position[axis] - a.position[axis]);
        c.texcoord[axis] = td - (d.position[axis] - c.position[axis]);
        b.texcoord[axis] = tb;
        d.texcoord[axis] = td;
    }
}

}  // namespace


void GameRenderPassStateMgr::Uninstantiate() { delete this; }

GameRenderPassStateMgr::GameRenderPassStateMgr()
    : m_target_states{GameRenderPassTargetState(), GameRenderPassTargetState()},
      m_current_screen_index(0),
      m_rendering_screen_num(1),
      m_present_screen_num(1),
      m_current_render_target_index(0),
      m_divide_line_angle(1.5707964f),
      m_rects{DividedScreenRect(), DividedScreenRect()} {
    m_buffer_indices[1].present = 1;
    m_buffer_indices[0].render = 0;
    m_buffer_indices[1].render = 1;
}

void GameRenderPassStateMgr::GetCurrentState(GameRenderPassState& state) const { state = m_state; }

void GameRenderPassStateMgr::GetCurrentTargetState(GameRenderPassTargetState& state) const {
    if (m_current_screen_index < SCREEN_NUM_MAX) state = m_target_states[m_current_screen_index];
}

void GameRenderPassStateMgr::GetCurrentTargetState(GameRenderPassTargetState& state, unsigned int screen) const {
    if (screen < SCREEN_NUM_MAX) state = m_target_states[screen];
}

const DividedScreenRect& GameRenderPassStateMgr::GetDividedScreenRect(unsigned int screen) const {
    return m_rects[screen];
}

unsigned int GameRenderPassStateMgr::GetPresentScreenNum() const { return m_present_screen_num; }

unsigned int GameRenderPassStateMgr::GetRenderingScreenNum() const { return m_rendering_screen_num; }

unsigned int GameRenderPassStateMgr::GetScreenCurrentRenderTargetIndex() const {
    return m_current_render_target_index;
}

unsigned int GameRenderPassStateMgr::GetScreenCurrentScreenIndex() const { return m_current_screen_index; }

void GameRenderPassStateMgr::GetScreenDivideLineParams(float& angle) const { angle = m_divide_line_angle; }

unsigned int GameRenderPassStateMgr::GetScreenPresentBufferIndex(unsigned int screen) const {
    if (screen >= SCREEN_NUM_MAX) return 0;
    return m_buffer_indices[screen].present;
}

unsigned int GameRenderPassStateMgr::GetScreenRenderBufferIndex(unsigned int screen) const {
    if (screen >= SCREEN_NUM_MAX) return 0;
    return m_buffer_indices[screen].render;
}

GameRenderPassStateMgr* GameRenderPassStateMgr::Instantiate(const char* name, int line, const char* file) {
    return new (name, line, file) GameRenderPassStateMgr;
}

void GameRenderPassStateMgr::UpdateScreenState(unsigned int screen_num, float angle) {
    unsigned int current = m_current_screen_index;
    unsigned int rendering = m_rendering_screen_num;
    unsigned int present = m_present_screen_num;
    if (screen_num <= SCREEN_NUM_MAX && rendering != screen_num) {
        // The screen count changed: restart the buffer rotation.
        current = 0;
        m_state.divided = (int)screen_num >= 2 && (int)screen_num <= SCREEN_NUM_MAX;
        rendering = screen_num;
        for (unsigned int i = 0; i < screen_num; ++i) {
            m_buffer_indices[i].Set(3 - rendering + i, i);
        }
        m_buffer_indices[0].present = 0;
        m_buffer_indices[0].render = 0;
    } else {
        current = (current + 1) % rendering;
        if (current == 0) {
            // Every screen rendered once: rotate the three buffers.
            for (unsigned int i = 0; i < rendering; ++i) {
                BufferIndex& index = m_buffer_indices[i];
                index.present = (index.present - rendering + 4) % 3;
                index.render = (index.render - rendering + 4) % 3;
            }
            present = rendering;
        }
    }
    if (angle != m_divide_line_angle || m_present_screen_num != present) {
        m_divide_line_angle = angle;
        calcDividedScreenRect(present, angle);
    }
    unsigned int render_target = m_buffer_indices[current].render;
    m_divide_line_angle = angle;
    m_current_screen_index = current;
    m_present_screen_num = present;
    m_current_render_target_index = render_target;
    m_rendering_screen_num = rendering;
}

void GameRenderPassStateMgr::UpdateState(const GameRenderPassState& state) { m_state = state; }

void GameRenderPassStateMgr::UpdateTargetState(const GameRenderPassTargetState& state) {
    if (m_current_screen_index < SCREEN_NUM_MAX) m_target_states[m_current_screen_index] = state;
}

void GameRenderPassStateMgr::UpdateTargetState(const GameRenderPassTargetState& state, unsigned int screen) {
    if (screen < SCREEN_NUM_MAX) m_target_states[screen] = state;
}

// Splits the screen along a line through the centre at `angle`. The first
// rectangle takes the corners on one side of the line, the second the rest.
void GameRenderPassStateMgr::calcDividedScreenRect(unsigned int screen_num, float angle) {
    m_rects[0] = DividedScreenRect();
    if (screen_num == 1) return;
    m_rects[1] = DividedScreenRect();

    const EmVector center(0.5f, 0.5f, 0.0f, 0.0f);
    float s = sinf(angle);
    float c = cosf(angle);
    EmVector dir(c, s, 0.0f, 0.0f);

    // Where the line crosses the top and bottom edges...
    float inv_sin = 1.0f / s;
    EmVector top = center;
    addTo(top, scaled(dir, -(inv_sin * center.y)));
    if (isInUnitRange(top.x)) {
        m_rects[0].vertices[2].position[0] = top.x;
        m_rects[0].vertices[2].position[1] = top.y;
        m_rects[1].vertices[0].position[0] = top.x;
        m_rects[1].vertices[0].position[1] = top.y;
    }
    EmVector bottom = center;
    addTo(bottom, scaled(dir, (1.0f - center.y) * inv_sin));
    if (isInUnitRange(bottom.x)) {
        m_rects[0].vertices[3].position[0] = bottom.x;
        m_rects[0].vertices[3].position[1] = bottom.y;
        m_rects[1].vertices[1].position[0] = bottom.x;
        m_rects[1].vertices[1].position[1] = bottom.y;
    }
    // ...and the left and right edges, used when it misses the other pair.
    float inv_cos = 1.0f / c;
    EmVector left = center;
    addTo(left, scaled(dir, -(inv_cos * center.x)));
    if (isInUnitRange(left.y) && !isInUnitRange(top.x)) {
        m_rects[0].vertices[1].position[0] = left.x;
        m_rects[0].vertices[1].position[1] = left.y;
        m_rects[1].vertices[0].position[0] = left.x;
        m_rects[1].vertices[0].position[1] = left.y;
    }
    EmVector right = center;
    addTo(right, scaled(dir, (1.0f - center.x) * inv_cos));
    if (isInUnitRange(right.y) && !isInUnitRange(bottom.x)) {
        m_rects[0].vertices[3].position[0] = right.x;
        m_rects[0].vertices[3].position[1] = right.y;
        m_rects[1].vertices[2].position[0] = right.x;
        m_rects[1].vertices[2].position[1] = right.y;
    }

    calcTexcoord(m_rects[0].vertices[0], m_rects[0].vertices[1], m_rects[0].vertices[2], m_rects[0].vertices[3], 0);
    calcTexcoord(m_rects[0].vertices[0], m_rects[0].vertices[2], m_rects[0].vertices[1], m_rects[0].vertices[3], 1);
    calcTexcoordDirect(m_rects[1].vertices[0], m_rects[1].vertices[1], m_rects[1].vertices[2], m_rects[1].vertices[3], 0);
    calcTexcoordDirect(m_rects[1].vertices[0], m_rects[1].vertices[2], m_rects[1].vertices[1], m_rects[1].vertices[3], 1);
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
