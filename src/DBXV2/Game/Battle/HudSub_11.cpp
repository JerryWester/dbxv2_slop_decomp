#include <math.h>
#include <string.h>

#include "XG/HeapManager.h"
#include "Game/Battle/HudSub_11.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Sprite/System.h"

namespace XG {
namespace Game {

namespace Sound {
int CreateAndPlayCue(int bank, int cue, int tag, void* source, void* velocity, void* listener, void* forward,
                     float maximum, int first, int category, int slot);
}

namespace Battle {

using Eva::EmMathConst;
using Eva::EmVector;

void RotateMatrixY(Eva::EmMatrix* out, const Eva::EmMatrix* matrix, float s, float c);

namespace {

const int kCueBank = 0x13e;
const float kZoomFrames = 7.0f;
const float kBeatFrames = 34.0f;

inline EmVector Scale(const EmVector& v, float factor) {
    EmVector result;
    result.v = _mm_mul_ps(v.v, _mm_set1_ps(factor));
    return result;
}
inline EmVector Normalize(const EmVector& v, float length) {
    if (length != 0.0f) return Scale(v, 1.0f / length);
    return v;
}

}  // namespace

const int HudSub_11::kNodes[SPRITE_NUM] = {8, 9, 11, 7, 5, 5, 5, 5, 5, 5, 5};

HudSub_11::HudSub_11()
    : m_flags(0),
      m_center(EmMathConst::vZero),
      m_alpha(1.0f),
      m_heading(0.0f),
      m_range(0.0f),
      m_near_range(0.0f),
      m_wide_range(0.0f),
      m_zoom(0.0f),
      m_mode(0),
      m_origin(EmMathConst::vZero),
      m_yaw(0.0f),
      m_beat(0.0f) {
    memset(m_sprites, 0, sizeof(m_sprites));
    memset(m_nodes, 0, sizeof(m_nodes));
    memset(m_marks, 0, sizeof(m_marks));
    ReleaseSprites();
    Reset();
    memset(m_nodes, -1, sizeof(m_nodes));
}

HudSub_11::~HudSub_11() { ReleaseSprites(); }

void HudSub_11::Reset() {
    m_flags = 0;
    memset(m_marks, 0, sizeof(m_marks));
    m_center = EmMathConst::vZero;
    m_alpha = 1.0f;
    m_heading = 0.0f;
    m_near_range = 50.0f;
    m_wide_range = 200.0f;
    m_zoom = 0.0f;
    m_range = m_near_range;
    m_mode = 0;
    m_origin = EmMathConst::vZero;
    m_yaw = 0.0f;
    m_beat = 0.0f;
}

void HudSub_11::Bind(void* provider, void* auxiliary) {
    for (int i = 0; i < SPRITE_NUM; ++i) {
        if (m_sprites[i]) continue;
        Sprite::Sprite* sprite = XG_NEW Sprite::Sprite;
        sprite->Bind(provider, auxiliary);
        sprite->SetFrame(0.0f);
        sprite->SetPaused(1);
        sprite->SetVisible(0);
        m_sprites[i] = sprite;
        m_nodes[i] = kNodes[i];
    }
}

void HudSub_11::Show() { m_flags |= FLAG_OPEN | FLAG_SHOWN; }

void HudSub_11::Hide(int at_once) { m_flags &= at_once ? ~(FLAG_OPEN | FLAG_SHOWN) : ~FLAG_OPEN; }

void HudSub_11::ToggleWide() {
    if (!m_sprites[1] || !(m_flags & FLAG_SHOWN)) return;
    if (!(m_flags & FLAG_WIDE)) {
        m_flags |= FLAG_WIDE;
    } else {
        m_flags &= ~FLAG_WIDE;
    }
    Sprite::Sprite* sprite = m_sprites[0];
    if (sprite) {
        sprite->SetFrame(0.0f);
        sprite->SetPaused(0);
        Sound::CreateAndPlayCue(kCueBank, 5, 0, nullptr, nullptr, nullptr, nullptr, -1.0f, 0, 0, 0);
    }
}

void HudSub_11::SetView(int mode, float heading, float near_range, float wide_range, const EmVector* origin,
                        float yaw) {
    m_heading = heading;
    m_wide_range = wide_range;
    m_mode = mode;
    m_near_range = near_range;
    m_origin = *origin;
    m_yaw = yaw;
    Sprite::Sprite* sprite = m_sprites[0];
    if (sprite) {
        sprite->GetFrameFloat();
        if (sprite->IsFinished(m_nodes[0], -1.0f)) {
            sprite->SetFrame(0.0f);
            sprite->SetPaused(1);
        }
    }
    if (m_sprites[1]) {
        if (m_flags & FLAG_WIDE) {
            if (m_zoom < kZoomFrames) {
                m_zoom += 1.0f;
            } else {
                m_zoom = kZoomFrames;
            }
        } else {
            if (m_zoom > 0.0f) {
                m_zoom -= 1.0f;
            } else {
                m_zoom = 0.0f;
            }
        }
    }
    m_range = m_zoom / kZoomFrames * (wide_range - near_range) + near_range;
    if (m_range < 1.0f) m_range = 1.0f;
}

int HudSub_11::SetMark(int index, int sprite, const EmVector* position, const EmVector* offset, int turned,
                       int drop_outside) {
    if (index < 0 || index > TARGET) return 0;
    Mark& mark = m_marks[index];
    mark.active = 0;
    mark.sprite = -1;
    mark.frame = -1.0f;
    mark.angle = 0.0f;
    if (!position) return 0;

    int outside = 0;
    const EmVector place = *position;
    const EmVector delta = place - m_origin;
    EmVector way;
    way.x = delta.x;
    way.y = 0.0f;
    way.z = delta.z;
    way.w = delta.w;
    float x, z, w;
    const float distance = sqrtf(way.x * way.x + way.z * way.z);
    if (drop_outside) {
        if (distance > m_range) {
            mark.frame = 1.0f;
            return 1;
        }
        x = place.x;
        z = place.z;
        w = place.w;
        mark.frame = 0.0f;
    } else {
        const float limit = m_range - m_range * 0.125f;
        if (distance > limit) {
            // At the edge.
            const EmVector edge = m_origin + Scale(Normalize(way, distance), limit);
            x = edge.x;
            z = edge.z;
            w = edge.w;
            mark.frame = 1.0f;
            outside = 1;
        } else {
            x = place.x;
            z = place.z;
            w = place.w;
            mark.frame = 0.0f;
        }
    }
    mark.sprite = sprite;

    Eva::EmMatrix matrix;
    for (int i = 0; i < 4; ++i) matrix.Row(i) = EmMathConst::mIdentity.Row(i);
    const EmVector back = -m_origin;
    matrix.m[3][0] = back.x;
    matrix.m[3][1] = back.y;
    matrix.m[3][2] = back.z;
    const float turn = m_yaw - m_heading;
    const float angle = turn - m_yaw;
    RotateMatrixY(&matrix, &matrix, sinf(angle), cosf(angle));
    const float scale = 80.0f / m_range;
    const EmVector scales(scale, scale, scale, 1.0f);
    for (int i = 0; i < 4; ++i) matrix.r[i] = _mm_mul_ps(matrix.r[i], scales.v);
    const EmVector turned_place(x * matrix.m[0][0] + z * matrix.m[2][0] + w * matrix.m[3][0],
                                x * matrix.m[0][1] + z * matrix.m[2][1] + w * matrix.m[3][1],
                                x * matrix.m[0][2] + z * matrix.m[2][2] + w * matrix.m[3][2],
                                x * matrix.m[0][3] + z * matrix.m[2][3] + w * matrix.m[3][3]);
    way.x = -turned_place.x;
    way.y = turned_place.z;
    way.z = 0.0f;
    mark.position = way;
    mark.angle = turned ? atan2f(mark.position.y, mark.position.x) * 57.29578f + 90.0f : 0.0f;
    mark.position.v = _mm_add_ps(mark.position.v, offset->v);
    mark.active = 1;
    return outside;
}

void HudSub_11::SetOther(int index, const EmVector* position, const EmVector* offset) {
    const int outside = SetMark(index, index + 4, position, offset, 1, 1);
    m_marks[index].frame = m_beat;
    m_nodes[index + 4] = outside ? 6 : kNodes[index + 4];
}

void HudSub_11::SetTarget(const EmVector* position, const EmVector* offset) { SetMark(TARGET, 3, position, offset, 0, 0); }

void HudSub_11::Update() {
    const int shown = m_flags & FLAG_SHOWN;
    const int open = m_flags & FLAG_OPEN;
    int visible = 0;

    Sprite::Sprite* base = m_sprites[2];
    if (base) {
        base->UpdateFrame();
        const float frame = base->GetFrameFloat();
        Eva::EmColor color;
        Sprite::sub_140365d00(&m_center, &color, nullptr, nullptr, base, m_nodes[2], frame, frame, 0.0f, 0);
        m_alpha = color.a;
        if (open) {
            if (frame < 5.0f) {
                base->SetPaused(0);
            } else {
                base->SetPaused(1);
                base->SetFrame(49.0f);
            }
            visible = 1;
        } else if (shown && frame != 0.0f) {
            if (frame > 55.0f) {
                base->SetPaused(1);
                base->SetFrame(0.0f);
            } else {
                base->SetPaused(0);
                if (frame < 50.0f) base->SetFrame(50.0f);
                visible = 1;
            }
        }
    }

    Sprite::Sprite* ring = m_sprites[0];
    if (ring) {
        ring->UpdateFrame();
        ring->SetVisible(visible);
    }
    Sprite::Sprite* zoom = m_sprites[1];
    if (zoom) {
        zoom->SetPaused(1);
        zoom->UpdateFrame();
        zoom->SetVisible(visible);
    }
    int others = 0;
    for (int i = 0; i < MARK_NUM; ++i) {
        const Mark& mark = m_marks[i];
        if (!mark.active || mark.sprite == -1) continue;
        Sprite::Sprite* sprite = m_sprites[mark.sprite];
        if (!sprite) continue;
        sprite->SetPaused(0);
        sprite->SetVisible(visible);
        sprite->UpdateFrame();
        if (i >= 0 && i <= LAST_OTHER) others = 1;
    }

    if (!open || !shown || !others) return;
    const int first = m_beat == 0.0f;
    m_beat += Common::GetNominalFrameRate() / Common::GetEffectiveFrameRate();
    if (m_beat >= kBeatFrames) {
        m_beat -= kBeatFrames;
    } else if (!first) {
        return;
    }
    Sound::CreateAndPlayCue(kCueBank, 4, 0, nullptr, nullptr, nullptr, nullptr, -1.0f, 0, 0, 0);
}

void HudSub_11::Draw() {
    Sprite::Sprite* ring = m_sprites[0];
    if (!ring || !m_sprites[1]) return;
    ring->DrawSimple(m_nodes[0], -1.0f, &m_center.x, m_alpha, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr, -1.0f, -1.0f,
                     -1.0f, nullptr, 0);
    ring->DrawSimple(m_nodes[1], m_zoom, &m_center.x, m_alpha, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, nullptr, -1.0f, -1.0f,
                     -1.0f, nullptr, 0);
    for (int i = 0; i < MARK_NUM; ++i) {
        const Mark& mark = m_marks[i];
        if (!mark.active) continue;
        if (mark.sprite == -1) continue;
        Sprite::Sprite* sprite = m_sprites[mark.sprite];
        if (!sprite) continue;
        EmVector position = mark.position;
        position.v = _mm_add_ps(position.v, m_center.v);
        sprite->DrawSimple(m_nodes[mark.sprite], mark.frame, &position.x, m_alpha, mark.angle, 1.0f, 1.0f, 1.0f, 1.0f,
                           nullptr, -1.0f, -1.0f, -1.0f, nullptr, 0);
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
