#include "Game/Battle/HudSub_02.h"
#include <math.h>
#include <string.h>
#include "Game/Battle/Core/MainSystem.h"
#include "Game/Sound/Handle.h"
#include "Game/Sound/System.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {

using Eva::EmMathConst;
using Eva::EmVector;

// GUESS: view of the quest system.
struct HudSub_02Quest {
    int sub_14080f640();  // not reviewed
    int IsDemoRunning();  // 0x140155da0
};
extern HudSub_02Quest* g_1415681b8;
extern Core::MainSystem* g_1415681c0;

// Not reviewed: gives the place on the screen from two pairs of positions.
EmVector sub_1401c6710(const EmVector& from_world, const EmVector& from, const EmVector& to_world, const EmVector& to);

// The last places of the marks.
EmVector g_1415814c0[HudSub_02::kMarks];

static const float kDegrees = 57.295776f;

static inline EmVector Subtract(EmVector a, const EmVector& b) {
    a.v = _mm_sub_ps(a.v, b.v);
    return a;
}
static inline EmVector Add(EmVector a, const EmVector& b) {
    a.v = _mm_add_ps(_mm_load_ps(&a.x), b.v);
    return a;
}
static inline EmVector Multiply(EmVector a, const EmVector& b) {
    EmVector r;
    _mm_store_ps(&r.x, _mm_mul_ps(_mm_load_ps(&a.x), b.v));
    return r;
}
static inline float Length(const EmVector& a) {
    return sqrtf(a.y * a.y + a.x * a.x + a.z * a.z);
}

HudSub_02::HudSub_02()
    : m_opaque3d0(0),
      m_goalAlpha3d8(kMaxAlpha),
      m_alpha3dc(kMaxAlpha),
      m_sound3e0(nullptr) {
    memset(m_sprites000, 0, sizeof(m_sprites000));
    memset(m_nodes0b8, 0, sizeof(m_nodes0b8));
    Release();
    Reset();
    for (int i = 0; i < kSprites; ++i) m_nodes0b8[i] = -1;
}

HudSub_02::~HudSub_02() {
    Release();
}

void HudSub_02::Stop() {
    Reset();
    SetCount(0);
}

void HudSub_02::Draw() {
    for (int i = 0; i < kSprites; ++i) {
        Sprite::Sprite* sprite = m_sprites000[i];
        if (sprite == nullptr) continue;
        int node = m_nodes0b8[i];
        EmVector position = EmMathConst::vZero;
        float angle = 0.0f;
        float digit = -1.0f;
        float alpha = 1.0f;
        if (node < 0 || !sprite->IsVisible()) continue;
        switch (i) {
        case kCursor:
            alpha = static_cast<float>(m_alpha3dc) * (1.0f / kMaxAlpha);
            position = m_cursor120.position;
            break;
        case kCursorMark:
            position = m_cursor120.position;
            break;
        case kCountBase:
            position = m_cursor120.position;
            position.x += 50.0f;
            position.y += -50.0f;
            break;
        case kCountOnes:
            position = m_cursor120.position;
            position.x += 50.0f;
            position.y += -50.0f;
            digit = m_cursor120.ones;
            break;
        case kCountTens:
            position = m_cursor120.position;
            position.x += 50.0f;
            position.y += -50.0f;
            digit = m_cursor120.tens;
            break;
        default:
            if (i >= kFirstMark && i <= kFirstMark + kMarks - 1) {
                const Mark& mark = m_marks160[i - kFirstMark];
                position = mark.position;
                angle = mark.angle;
                node = mark.node;
                if (mark.is_hidden) continue;
                if (node < 0) continue;
            } else if (i >= kFirstLine && i <= kFirstLine + kLines * 2 - 1) {
                const int index = i - kFirstLine;
                const Line& line = m_lines2e0[index / 2];
                position = line.position;
                alpha = line.alpha;
                if ((index & 1) == 0) {
                    angle = line.angle;
                    node = line.node0;
                } else {
                    node = line.node1;
                }
            }
            break;
        }
        sprite->DrawSimple(node, -1.0f, &position.x, alpha, angle, 1.0f, 1.0f, 1.0f, 1.0f, nullptr, digit, -1.0f, -1.0f,
                           nullptr, 0);
    }
}

void HudSub_02::Release() {
    if (m_sound3e0 != nullptr) {
        m_sound3e0->StopWithReleaseTime(500);
        Menu::sub_140363bf0(m_sound3e0);
        m_sound3e0 = nullptr;
    }
    for (int i = 0; i < kSprites; ++i) {
        if (m_sprites000[i] != nullptr) {
            delete m_sprites000[i];
            m_sprites000[i] = nullptr;
        }
    }
}

int HudSub_02::GetTarget() {
    if (m_cursor120.kind == kKind2) return -1;
    return m_cursor120.target;
}

void HudSub_02::Reset() {
    m_cursor120.target = -1;
    m_cursor120.part = -1;
    m_cursor120.position = EmMathConst::vZero;
    m_cursor120.is_marked = 0;
    for (unsigned char i = 0; i < kMarks; ++i) {
        m_marks160[i].angle = 0.0f;
        m_marks160[i].position = EmMathConst::vZero;
    }
    for (int i = 0; i < kLines; ++i) {
        m_lines2e0[i].position = EmMathConst::vZero;
        m_lines2e0[i].angle = 0.0f;
        m_lines2e0[i].node0 = -1;
        m_lines2e0[i].node1 = -1;
        m_lines2e0[i].alpha = 1.0f;
        m_lines2e0[i].flag = 0;
    }
}

void HudSub_02::SetLine(int, int index, const EmVector& from, const EmVector& to, const EmVector& from_world,
                        const EmVector& to_world, int is_hidden, int flag, int is_faded) {
    if (static_cast<unsigned int>(index) > kLines - 1) return;
    const int first = kFirstLine + index * 2;
    Sprite::Sprite* sprite0 = m_sprites000[first];
    Sprite::Sprite* sprite1 = m_sprites000[first + 1];
    if (sprite0 == nullptr || sprite1 == nullptr) return;
    Line& line = m_lines2e0[index];
    line.flag = flag;
    line.position = sub_1401c6710(from_world, from, to_world, to);
    const EmVector way = line.position - from;
    line.angle = atan2f(way.x, -way.y) * kDegrees;
    const float distance = Length(Subtract(to_world, from_world));
    if (is_faded && distance <= 22.0f) {
        const float rest = distance - 10.0f;
        line.alpha = (rest > 0.0f ? rest : 0.0f) * (1.0f / 12.0f);
    } else {
        line.alpha = 1.0f;
    }
    if (is_hidden && !sprite0->IsVisible() && !sprite1->IsVisible()) {
        // SetCursor and SetMark repeat this code: nothing shows a function for it.
        if (m_sound3e0 == nullptr) m_sound3e0 = Sound::CreateHandle(2, 0);
        HudSub_02Quest* quest = g_1415681b8;
        int is_heard = 1;
        if (quest != nullptr && g_1415681c0->IsGbbMode() && (quest->sub_14080f640() || quest->IsDemoRunning())) {
            is_heard = 0;
        }
        if (m_sound3e0 != nullptr && is_heard) {
            m_sound3e0->StopWithReleaseTime(0);
            m_sound3e0->PlayCue(kCueLine, 0, 0, 0, 0);
        }
        sprite0->SetFrame(0.0f);
        sprite1->SetFrame(0.0f);
    }
    sprite0->SetPaused(!is_hidden);
    sprite1->SetPaused(!is_hidden);
    sprite0->SetVisible(is_hidden);
    sprite1->SetVisible(is_hidden);
    if (sprite0->GetFrameFloat() > 100.0f) {
        sprite0->SetFrame(0.0f);
        sprite1->SetFrame(0.0f);
    }
    if (line.flag == 0) {
        line.node0 = 13;
        line.node1 = 14;
    } else {
        line.node0 = 11;
        line.node1 = 12;
    }
}

void HudSub_02::SetCursor(int kind, int target, int part, int is_marked, int count, const EmVector& position,
                          int is_hidden) {
    m_cursor120.is_marked = 0;
    const int old_node = m_nodes0b8[kCursor];
    if (kind == kKind5) {
        m_cursor120.is_marked = is_marked;
        m_nodes0b8[kCursorMark] = 10;
        m_nodes0b8[kCursor] = 9;
    } else if (kind == kKind2) {
        m_nodes0b8[kCursor] = 2;
        count = 0;
    } else if (kind == kKind1) {
        m_nodes0b8[kCursor] = 1;
    } else if (kind == kKind3) {
        m_nodes0b8[kCursor] = 0;
    } else if (kind == kKind0) {
        m_nodes0b8[kCursor] = 0;
    } else if (kind == kKind6) {
        m_nodes0b8[kCursor] = 3;
    }
    Sprite::Sprite* cursor = m_sprites000[kCursor];
    if (cursor == nullptr) return;
    if (target < 0) {
        cursor->SetPaused(0);
        const float frame = cursor->GetFrameFloat();
        if (frame < 99.0f) {
            cursor->SetFrame(99.0f);
        } else if (frame > 149.0f) {
            cursor->SetPaused(1);
            cursor->SetFrame(0.0f);
            cursor->SetVisible(0);
        }
    } else if (old_node == m_nodes0b8[kCursor] && target == m_cursor120.target && (kind != kKind3 || part == m_cursor120.part)) {
        if (cursor->GetFrameFloat() >= 99.0f) cursor->SetFrame(50.0f);
        cursor->SetVisible(1);
        m_cursor120.position = position;
    } else {
        cursor->SetPaused(0);
        cursor->SetFrame(0.0f);
        cursor->SetVisible(1);
        m_cursor120.position = position;
        m_wait3d4 = 0.7f;
        m_alpha3dc = kMaxAlpha;
        if (m_sound3e0 == nullptr) m_sound3e0 = Sound::CreateHandle(2, 0);
        HudSub_02Quest* quest = g_1415681b8;
        int is_heard = 1;
        if (quest != nullptr && g_1415681c0->IsGbbMode() && (quest->sub_14080f640() || quest->IsDemoRunning())) {
            is_heard = 0;
        }
        if (m_sound3e0 != nullptr && is_heard) {
            m_sound3e0->StopWithReleaseTime(0);
            m_sound3e0->PlayCue(kCueCursor, 0, 0, 0, 0);
        }
    }
    m_cursor120.target = target;
    m_cursor120.part = part;
    m_cursor120.kind = kind;
    SetCount(count);
    if (m_cursor120.position.z > 1.0f) cursor->SetVisible(0);

    Sprite::Sprite* mark = m_sprites000[kCursorMark];
    if (mark != nullptr) {
        const float frame = mark->GetFrameFloat();
        if (m_cursor120.is_marked) {
            if (frame >= 5.0f) {
                if (frame < 20.0f) {
                    mark->SetPaused(1);
                    mark->SetVisible(1);
                    mark->SetFrame(19.0f);
                } else {
                    mark->SetPaused(0);
                    mark->SetVisible(1);
                    mark->SetFrame(0.0f);
                }
            } else {
                mark->SetPaused(0);
                mark->SetVisible(1);
            }
        } else if (frame >= 25.0f) {
            mark->SetPaused(1);
            mark->SetVisible(0);
            mark->SetFrame(0.0f);
        } else if (frame >= 20.0f) {
            mark->SetPaused(0);
            mark->SetVisible(1);
        } else if (frame >= 5.0f) {
            mark->SetFrame(20.0f);
            mark->SetPaused(0);
            mark->SetVisible(1);
        } else if (frame == 0.0f) {
            mark->SetPaused(1);
            mark->SetVisible(0);
        } else {
            mark->SetPaused(0);
            mark->SetVisible(1);
        }
    }
    if (is_hidden) {
        cursor->SetVisible(0);
        if (mark != nullptr) mark->SetVisible(0);
    }
}

void HudSub_02::SetMark(int, int index, int node, int is_hidden, const EmVector& from, const EmVector& to,
                        const EmVector& from_world, const EmVector& to_world) {
    if (static_cast<unsigned int>(index) > kMarks - 1) return;
    Sprite::Sprite* sprite = m_sprites000[kFirstMark + index];
    if (sprite == nullptr) return;
    Mark& mark = m_marks160[index];
    mark.is_hidden = is_hidden;
    int is_visible = 0;
    if (node >= 0) {
        mark.position = from;
        mark.position = Add(from, Multiply(EmVector(0.5f, 0.5f, 0.5f, 0.5f), Subtract(to, from)));
        EmVector place;
        place = sub_1401c6710(from_world, from, to_world, to);
        g_1415814c0[index] = place;
        mark.position = place;
        const EmVector way = place - from;
        mark.angle = atan2f(way.x, -way.y) * kDegrees;
        mark.node = node;
        is_visible = 1;
    }
    const float distance = Length(Subtract(to_world, from_world));
    m_goalAlpha3d8 = distance <= 15.0f ? static_cast<int>((distance - 3.0f) * 8.0f) : 96;
    if (!sprite->IsVisible() && is_visible && node == 4) {
        if (m_sound3e0 == nullptr) m_sound3e0 = Sound::CreateHandle(2, 0);
        HudSub_02Quest* quest = g_1415681b8;
        int is_heard = 1;
        if (quest != nullptr && g_1415681c0->IsGbbMode() && (quest->sub_14080f640() || quest->IsDemoRunning())) {
            is_heard = 0;
        }
        if (m_sound3e0 != nullptr && is_heard) {
            m_sound3e0->StopWithReleaseTime(0);
            m_sound3e0->PlayCue(kCueLine, 0, 0, 0, 0);
        }
    }
    sprite->SetPaused(!is_visible);
    sprite->SetVisible(is_visible);
}

void HudSub_02::SetSprite(int index, void* provider, void* auxiliary, int node) {
    if (m_sprites000[index] != nullptr || node < 0) return;
    Sprite::Sprite* sprite = new (nullptr, -1, nullptr) Sprite::Sprite();
    sprite->Bind(provider, auxiliary);
    sprite->SetFrame(0.0f);
    sprite->SetPaused(1);
    sprite->SetVisible(0);
    m_sprites000[index] = sprite;
    m_nodes0b8[index] = node;
}

void HudSub_02::Update(float elapsed) {
    if (m_sprites000[kCountBase] != nullptr && m_sprites000[kCountOnes] != nullptr &&
        m_sprites000[kCountTens] != nullptr) {
        Sprite::Sprite* base = m_sprites000[kCountBase];
        Sprite::Sprite* ones = m_sprites000[kCountOnes];
        Sprite::Sprite* tens = m_sprites000[kCountTens];
        const int count = m_cursor120.count;
        const float frame = base->GetFrameFloat();
        if (count <= 0) {
            if (frame >= 110.0f) {
                base->SetPaused(1);
                base->SetVisible(0);
                ones->SetPaused(1);
                ones->SetVisible(0);
                tens->SetPaused(1);
                tens->SetVisible(0);
            } else {
                base->SetPaused(0);
                ones->SetPaused(0);
                tens->SetPaused(0);
            }
        } else if (frame >= 99.0f) {
            base->SetPaused(1);
            ones->SetPaused(1);
            tens->SetPaused(1);
            base->SetFrame(99.0f);
            ones->SetFrame(99.0f);
            tens->SetFrame(99.0f);
        } else if (frame >= 48.0f && frame < 50.0f) {
            base->SetPaused(1);
            ones->SetPaused(1);
            tens->SetPaused(1);
            base->SetFrame(49.0f);
            ones->SetFrame(49.0f);
            tens->SetFrame(49.0f);
        }
    }

    if (m_goalAlpha3d8 >= kMaxAlpha) {
        m_wait3d4 = 0.7f;
        if (m_alpha3dc < m_goalAlpha3d8) {
            const int alpha = m_alpha3dc + kAlphaStep;
            m_alpha3dc = alpha <= m_goalAlpha3d8 ? alpha : m_goalAlpha3d8;
        }
    } else {
        m_wait3d4 -= elapsed;
        if (m_wait3d4 <= 0.0f && m_alpha3dc > m_goalAlpha3d8) {
            m_alpha3dc -= kAlphaStep;
            if (m_alpha3dc < m_goalAlpha3d8) m_alpha3dc = m_goalAlpha3d8;
        } else if (m_alpha3dc < m_goalAlpha3d8) {
            const int alpha = m_alpha3dc + kAlphaStep;
            m_alpha3dc = alpha <= m_goalAlpha3d8 ? alpha : m_goalAlpha3d8;
        }
    }

    for (int i = 0; i < kSprites; ++i) {
        Sprite::Sprite* sprite = m_sprites000[i];
        if (sprite != nullptr) sprite->UpdateFrame();
    }
    if (m_sound3e0 != nullptr && m_sound3e0->IsStopped()) {
        Menu::sub_140363bf0(m_sound3e0);
        m_sound3e0 = nullptr;
    }
}

void HudSub_02::SetCount(int count) {
    if (m_sprites000[kCountBase] == nullptr || m_sprites000[kCountOnes] == nullptr ||
        m_sprites000[kCountTens] == nullptr) {
        return;
    }
    Sprite::Sprite* base = m_sprites000[kCountBase];
    Sprite::Sprite* ones = m_sprites000[kCountOnes];
    Sprite::Sprite* tens = m_sprites000[kCountTens];
    if (m_cursor120.count == count) return;
    const float frame = ones->GetFrameFloat();
    if (count <= 1) {
        if (frame >= 0.0f && frame < 110.0f && m_cursor120.count > 1) {
            if (frame >= 100.0f) {
                base->SetPaused(0);
                ones->SetPaused(0);
                base->SetVisible(1);
                ones->SetVisible(1);
                tens->SetPaused(count < 10);
                tens->SetVisible(count >= 10);
            } else {
                base->SetFrame(100.0f);
                ones->SetFrame(100.0f);
                tens->SetFrame(100.0f);
                base->SetPaused(0);
                ones->SetPaused(0);
                const int is_hidden = m_cursor120.count > 1;
                base->SetVisible(is_hidden);
                ones->SetVisible(is_hidden);
                if (m_cursor120.count < 10) {
                    tens->SetPaused(1);
                    tens->SetVisible(0);
                } else {
                    tens->SetPaused(0);
                    tens->SetVisible(1);
                }
            }
        } else {
            base->SetPaused(1);
            ones->SetPaused(1);
            tens->SetPaused(1);
            base->SetVisible(0);
            ones->SetVisible(0);
            tens->SetVisible(0);
        }
    } else if (count >= 99) {
        if (m_cursor120.count < 99) {
            base->SetFrame(50.0f);
            ones->SetFrame(50.0f);
        } else {
            base->SetFrame(base->IsVisible() ? 0.0f : 50.0f);
            ones->SetFrame(0.0f);
        }
        base->SetVisible(1);
        ones->SetVisible(1);
        base->SetPaused(0);
        ones->SetPaused(0);
        tens->SetFrame(0.0f);
        tens->SetVisible(0);
        tens->SetPaused(1);
        m_nodes0b8[kCountOnes] = 33;
        m_nodes0b8[kCountTens] = -1;
        m_nodes0b8[kCountBase] = 30;
    } else {
        base->SetFrame(base->IsVisible() ? 0.0f : 50.0f);
        ones->SetFrame(0.0f);
        tens->SetFrame(0.0f);
        base->SetVisible(1);
        ones->SetVisible(1);
        base->SetPaused(0);
        ones->SetPaused(0);
        tens->SetVisible(count >= 10);
        tens->SetPaused(count < 10);
        m_nodes0b8[kCountOnes] = 31;
        m_nodes0b8[kCountTens] = 32;
        m_cursor120.ones = static_cast<float>(count % 10);
        m_cursor120.tens = static_cast<float>(count / 10);
        m_nodes0b8[kCountBase] = 30;
    }
    m_cursor120.count = count;
}
}}}  // namespace XG::Game::Battle
