#include <windows.h>
#include <math.h>
#include "Eva/EmSprite.h"

namespace XG {
namespace Eva {

// GUESS: the per-thread sprite work area. Its accum stack lives at 0x110.
template <class T>
struct EmFixedStack {
    void* m_unk00;
    T* m_data;              // 0x08
    unsigned int m_capacity; // 0x10
    unsigned int m_count;    // 0x14

    void Push(const T& value);
};

struct EmSpriteWork {
    char m_unk000[0x110];
    EmFixedStack<EmSpriteAccum> m_accum_stack;  // 0x110
};

EmSpriteWork* GetSpriteWork();
EmSpriteAccum* GetDefaultSpriteAccum();
extern CRITICAL_SECTION g_sprite_lock;

static const float kDegToRad = 3.14159265f / 180.0f;

EmSpriteAccum::EmSpriteAccum() { SetDefaultValue(); }

void EmSpriteAccum::SetDefaultValue() {
    m_flags = 0;
    m_translate_x = 0.0f;
    m_translate_y = 0.0f;
    m_translate_z = 0.0f;
    m_offset_x = 0.0f;
    m_offset_y = 0.0f;
    m_trans_scale_x = 1.0f;
    m_trans_scale_y = 1.0f;
    m_rotate = 0.0f;
    m_scale_x = 1.0f;
    m_scale_y = 1.0f;
    m_fade.value = 0;
    for (int i = 0; i < 4; i++) m_color[i].Set(1.0f, 1.0f, 1.0f, 1.0f);
}

void EmSpriteAccum::SetFlag(unsigned int flag, int on) {
    if (on) m_flags |= flag;
    else m_flags &= ~flag;
}
void EmSpriteAccum::OnFlag(unsigned int flag) { m_flags |= flag; }
void EmSpriteAccum::OffFlag(unsigned int flag) { m_flags &= ~flag; }

void EmSpriteAccum::SetTranslate(float x, float y, float z) {
    m_translate_x = x;
    m_translate_y = y;
    m_translate_z = z;
}
void EmSpriteAccum::SetTrans(const EMS_TRANS* trans) { SetTranslate(trans->x, trans->y, trans->z); }
void EmSpriteAccum::SetTransScale(float x, float y) {
    m_trans_scale_x = x;
    m_trans_scale_y = y;
}
void EmSpriteAccum::SetRotate(float rotate) { m_rotate = rotate; }
void EmSpriteAccum::SetScale(float x, float y) {
    m_scale_x = x;
    m_scale_y = y;
}
void EmSpriteAccum::SetMotion(const EMS_MOTION* motion) {
    SetScale(motion->scale_x, motion->scale_y);
    SetRotate(motion->rotate);
    SetTransScale(motion->trans_scale_x, motion->trans_scale_y);
}

void EmSpriteAccum::SetColor(const EmColor& color) {
    m_color[3] = color;
    m_color[2] = color;
    m_color[1] = color;
    m_color[0] = color;
}
void EmSpriteAccum::SetColor(const EmColor& c0, const EmColor& c1, const EmColor& c2, const EmColor& c3) {
    m_color[0] = c0;
    m_color[1] = c1;
    m_color[2] = c2;
    m_color[3] = c3;
}
void EmSpriteAccum::SetColor(float r, float g, float b, float a) {
    m_color[0].r = r;
    m_color[0].g = g;
    m_color[0].b = b;
    m_color[0].a = a;
    m_color[1].r = r;
    m_color[1].g = g;
    m_color[1].b = b;
    m_color[1].a = a;
    m_color[2].r = r;
    m_color[2].g = g;
    m_color[2].b = b;
    m_color[2].a = a;
    m_color[3].r = r;
    m_color[3].g = g;
    m_color[3].b = b;
    m_color[3].a = a;
}
void EmSpriteAccum::SetColor(float r0, float g0, float b0, float a0, float r1, float g1, float b1, float a1,
                             float r2, float g2, float b2, float a2, float r3, float g3, float b3, float a3) {
    m_color[0].Set(r0, g0, b0, a0);
    m_color[1].Set(r1, g1, b1, a1);
    m_color[2].Set(r2, g2, b2, a2);
    m_color[3].Set(r3, g3, b3, a3);
}
void EmSpriteAccum::SetFade(const EmColor32& fade) { m_fade = fade; }

static inline unsigned int toColorByte(float f) {
    float v = f * 255.0f;
    if (v < 0.0f) v = 0.0f;
    unsigned int u = static_cast<unsigned int>(v);
    return u < 255 ? u : 255;
}

void EmSpriteAccum::SetFade(float r, float g, float b, float a) {
    m_fade.SetR(toColorByte(r));
    m_fade.SetG(toColorByte(g));
    m_fade.SetB(toColorByte(b));
    m_fade.SetA(toColorByte(a));
}

void EmSpriteAccum::SetMaterial(const EMS_MATERIAL* material, const EMS_MATERIAL_EX* ex) {
    if (!ex) SetColor(material->color);
    else SetColor(material->color, ex->color[0], ex->color[1], ex->color[2]);
    SetFade(material->fade);
}

float EmSpriteAccum::GetTranslateX() const { return m_translate_x; }
float EmSpriteAccum::GetTranslateY() const { return m_translate_y; }
float EmSpriteAccum::GetTranslateZ() const { return m_translate_z; }
float EmSpriteAccum::GetTransScaleX() const { return m_trans_scale_x; }
float EmSpriteAccum::GetTransScaleY() const { return m_trans_scale_y; }
float EmSpriteAccum::GetScaleX() const { return m_scale_x; }
float EmSpriteAccum::GetScaleY() const { return m_scale_y; }
const EmColor& EmSpriteAccum::GetColor(int index) const { return m_color[index]; }
const EmColor32& EmSpriteAccum::GetFade() const { return m_fade; }

void EmSpriteAccum::Accumulate(const EmSpriteAccum* other) {
    AccumulateTrans(other->m_translate_x, other->m_translate_y, other->m_translate_z);
    AccumulateMotion(other->m_scale_x, other->m_scale_y, other->m_rotate, other->m_trans_scale_x,
                     other->m_trans_scale_y);
    AccumulateMaterial(other->m_color[0], other->m_color[1], other->m_color[2], other->m_color[3], other->m_fade);
    m_flags |= other->m_flags;
}

void EmSpriteAccum::AccumulateTrans(float x, float y, float z) {
    if (m_flags & FLAG_NO_ACCUM_TRANS) return;
    if (m_flags & FLAG_REPLACE_TRANS) {
        SetTranslate(x, y, z);
        return;
    }
    float sx = x * m_trans_scale_x;
    float sy = y * m_trans_scale_y;
    if (m_rotate != 0.0f) {
        float r = m_rotate * kDegToRad;
        float s = sinf(r);
        float c = cosf(r);
        m_translate_x += sx * c - sy * s;
        m_translate_y += sx * s + sy * c;
    } else {
        m_translate_x += sx;
        m_translate_y += sy;
    }
    m_translate_z += z;
}

void EmSpriteAccum::AccumulateTrans(const EMS_TRANS* trans) { AccumulateTrans(trans->x, trans->y, trans->z); }

void EmSpriteAccum::AccumulateMotion(float scale_x, float scale_y, float rotate, float trans_scale_x,
                                     float trans_scale_y) {
    if (m_flags & FLAG_NO_ACCUM_MOTION) return;
    if (m_flags & FLAG_REPLACE_MOTION) {
        m_trans_scale_x = trans_scale_x;
        m_trans_scale_y = trans_scale_y;
        m_scale_x = scale_x;
        m_scale_y = scale_y;
        m_rotate = rotate;
    } else {
        m_trans_scale_x *= trans_scale_x;
        m_trans_scale_y *= trans_scale_y;
        m_scale_x *= scale_x;
        m_scale_y *= scale_y;
        m_rotate += rotate;
    }
}

void EmSpriteAccum::AccumulateMotion(const EMS_MOTION* motion) {
    AccumulateMotion(motion->scale_x, motion->scale_y, motion->rotate, motion->trans_scale_x, motion->trans_scale_y);
}

void EmSpriteAccum::AccumulateMaterial(const EmColor& color, const EmColor32& fade) {
    AccumulateMaterial(color, color, color, color, fade);
}

static inline void mulColor(EmColor& dst, const EmColor& src) {
    dst.r *= src.r;
    dst.g *= src.g;
    dst.b *= src.b;
    dst.a *= src.a;
}

void EmSpriteAccum::AccumulateMaterial(const EmColor& c0, const EmColor& c1, const EmColor& c2, const EmColor& c3,
                                       const EmColor32& fade) {
    if (m_flags & FLAG_NO_ACCUM_MATERIAL) return;
    if (m_flags & FLAG_REPLACE_MATERIAL) {
        m_color[0] = c0;
        m_color[1] = c1;
        m_color[2] = c2;
        m_color[3] = c3;
        m_fade = fade;
        return;
    }
    mulColor(m_color[0], c0);
    mulColor(m_color[1], c1);
    mulColor(m_color[2], c2);
    mulColor(m_color[3], c3);
    m_fade.Add(fade);
}

void EmSpriteAccum::AccumulateMaterial(const EMS_MATERIAL* material, const EMS_MATERIAL_EX* ex) {
    AccumulateMaterial(material->color, material->color, material->color, material->color, material->fade);
}

void EmSpriteAccum::ApplyTrans(float& x, float& y, float& z) const {
    if (m_flags & FLAG_OFFSET_ONLY) {
        x += m_offset_x;
        y += m_offset_y;
        return;
    }
    if (m_flags & FLAG_REPLACE_TRANS) {
        x = m_translate_x;
        y = m_translate_y;
        z = m_translate_z;
    } else {
        if (!(m_flags & FLAG_NO_APPLY_MOTION)) {
            if (m_rotate != 0.0f) {
                float r = m_rotate * kDegToRad;
                float s = sinf(r);
                float c = cosf(r);
                float px = m_trans_scale_x * x;
                float py = m_trans_scale_y * y;
                x = px * c - py * s;
                y = px * s + py * c;
            } else {
                x *= m_trans_scale_x;
                y *= m_trans_scale_y;
            }
        }
        x += m_translate_x;
        y += m_translate_y;
        z += m_translate_z;
    }
    x += m_offset_x;
    y += m_offset_y;
}

void EmSpriteAccum::ApplyTrans(EMS_TRANS* trans) const { ApplyTrans(trans->x, trans->y, trans->z); }

void EmSpriteAccum::ApplyMotion(float& scale_x, float& scale_y, float& rotate) const {
    if (m_flags & FLAG_NO_APPLY_MOTION) return;
    if (m_flags & FLAG_REPLACE_MOTION) {
        scale_x = m_scale_x;
        scale_y = m_scale_y;
        rotate = m_rotate;
    } else {
        scale_x *= m_scale_x;
        scale_y *= m_scale_y;
        rotate += m_rotate;
    }
}

void EmSpriteAccum::ApplyMotion(EMS_MOTION* motion) const {
    ApplyMotion(motion->scale_x, motion->scale_y, motion->rotate);
}

void EmSpriteAccum::ApplyMaterial(EmColor& color, EmColor32& fade) const {
    if (m_flags & FLAG_NO_APPLY_MATERIAL) return;
    if (m_flags & FLAG_REPLACE_MATERIAL) {
        color = m_color[0];
        fade = m_fade;
        return;
    }
    mulColor(color, m_color[0]);
    fade += m_fade;
}

void EmSpriteAccum::ApplyMaterial(EmColor& c0, EmColor& c1, EmColor& c2, EmColor& c3, EmColor32& fade) const {
    if (m_flags & FLAG_NO_APPLY_MATERIAL) return;
    if (m_flags & FLAG_REPLACE_MATERIAL) {
        c0 = m_color[0];
        c1 = m_color[1];
        c2 = m_color[2];
        c3 = m_color[3];
        fade = m_fade;
        return;
    }
    mulColor(c0, m_color[0]);
    mulColor(c1, m_color[1]);
    mulColor(c2, m_color[2]);
    mulColor(c3, m_color[3]);
    fade += m_fade;
}

void EmSpriteAccum::ApplyMaterial(EMS_MATERIAL* material, EMS_MATERIAL_EX* ex) const {
    if (!ex) ApplyMaterial(material->color, material->fade);
    else ApplyMaterial(material->color, ex->color[0], ex->color[1], ex->color[2], material->fade);
}

EmSpriteAccum* EmSpriteAccum::GetTop() {
    EmSpriteWork* work = GetSpriteWork();
    if (work->m_accum_stack.m_count == 0) return GetDefaultSpriteAccum();
    return &work->m_accum_stack.m_data[work->m_accum_stack.m_count - 1];
}

void EmSpriteAccum::Push(const EmSpriteAccum* accum) {
    EnterCriticalSection(&g_sprite_lock);
    EmSpriteWork* work = GetSpriteWork();
    if (!accum) {
        if (work->m_accum_stack.m_count == 0) work->m_accum_stack.Push(*GetDefaultSpriteAccum());
        else work->m_accum_stack.Push(work->m_accum_stack.m_data[work->m_accum_stack.m_count - 1]);
    } else {
        work->m_accum_stack.Push(*accum);
    }
}

void EmSpriteAccum::Pop() {
    EmSpriteWork* work = GetSpriteWork();
    if (work->m_accum_stack.m_count == 0) GetDefaultSpriteAccum();
    else work->m_accum_stack.m_count--;
    LeaveCriticalSection(&g_sprite_lock);
}

}  // namespace Eva
}  // namespace XG
