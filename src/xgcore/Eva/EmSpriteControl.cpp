#include "Eva/EmSprite.h"

namespace XG {
namespace Eva {

bool EmSpriteControl::s_lock_step_size = false;

EmSpriteControl::EmSpriteControl() { Invalidate(); }

void EmSpriteControl::Initialize(const EMS_KEY* keys, int key_count, int frame_count, int loop) {
    m_keys = keys;
    m_key_count = key_count;
    m_frame = Fix::FromRaw(0);
    m_frame_count = Fix::FromInt(frame_count);
    m_step = Fix::FromRaw(Fix::One());
    m_key_id = 0;
    m_loop_count = 0;
    m_loop = loop;
}

void EmSpriteControl::Invalidate() {
    m_loop_count = -1;
    m_keys = 0;
    m_key_count = 0;
    m_frame = Fix::FromRaw(0);
    m_frame_count = Fix::FromRaw(0);
    m_step = Fix::FromRaw(0);
    m_key_id = 0;
    m_loop = 0;
}

int EmSpriteControl::IsActive() const { return m_keys != 0; }
int EmSpriteControl::IsFinished() const { return m_loop_count != 0; }
int EmSpriteControl::IsLoop() const { return m_loop; }
void EmSpriteControl::SetLoop(int loop) { m_loop = loop; }

EmSpriteControl::Fix EmSpriteControl::GetFrameFix() const { return m_frame; }
void EmSpriteControl::SetFrameFix(Fix frame) { m_frame = frame; }
int EmSpriteControl::GetFrameInt() const { return m_frame.ToInt(); }
void EmSpriteControl::SetFrameInt(int frame) { m_frame = Fix::FromInt(frame); }
float EmSpriteControl::GetFrameFloat() const { return m_frame.ToFloat(); }
void EmSpriteControl::SetFrameFloat(float frame) { m_frame = Fix::FromFloat(frame); }
float EmSpriteControl::GetFramePer() const { return m_frame.ToFloat() / m_frame_count.ToFloat(); }
void EmSpriteControl::SetFramePer(float per) { m_frame = Fix::FromFloat(m_frame_count.ToFloat() * per); }
EmSpriteControl::Fix EmSpriteControl::GetFrameCountFix() const { return m_frame_count; }
int EmSpriteControl::GetFrameCountInt() const { return m_frame_count.ToInt(); }
float EmSpriteControl::GetFrameCountFloat() const { return m_frame_count.ToFloat(); }
EmSpriteControl::Fix EmSpriteControl::GetStepFix() const { return m_step; }
void EmSpriteControl::SetStepFix(Fix step) { m_step = step; }
int EmSpriteControl::GetStepInt() const { return m_step.ToInt(); }
void EmSpriteControl::SetStepInt(int step) { m_step = Fix::FromInt(step); }
float EmSpriteControl::GetStepFloat() const { return m_step.ToFloat(); }
void EmSpriteControl::SetStepFloat(float step) { m_step = Fix::FromFloat(step); }
void EmSpriteControl::SetStepCount(int count) { m_step = Fix::FromRaw(m_frame_count.value / count); }

void EmSpriteControl::Next(Fix scale) {
    Fix step = scale * m_step;
    if (s_lock_step_size) step = Fix::FromRaw(Fix::One());
    m_frame += step;
}

void EmSpriteControl::Prev(Fix scale) { m_frame -= scale * m_step; }

void EmSpriteControl::Update() {
    calcCurrentFrame();
    calcCurrentKeyId();
}

short EmSpriteControl::GetKeyId(int offset) const { return static_cast<short>(wrapKeyId(m_key_id + offset)); }

const EMS_KEY* EmSpriteControl::GetKey(int offset) const {
    if (!m_keys) return 0;
    return &m_keys[static_cast<short>(wrapKeyId(m_key_id + offset))];
}

unsigned short EmSpriteControl::GetInterpolationType() const {
    if (!m_keys) return 0;
    return m_keys[m_key_id].interpolation;
}

float EmSpriteControl::GetInterpolationRate() const {
    if (!m_keys) return 0.0f;
    int id = m_key_id;
    int next = static_cast<short>(wrapKeyId(id + 1));
    Fix start = Fix::FromInt(m_keys[id].frame);
    Fix end;
    if (next > id) end = Fix::FromInt(m_keys[next].frame);
    else end = m_frame_count;
    Fix len = end - start;
    Fix pos = m_frame - start;
    return pos.ToFloat() / len.ToFloat();
}

void EmSpriteControl::calcCurrentFrame() {
    if (m_frame.value >= m_frame_count.value) {
        if (m_loop) {
            m_frame -= Fix::FromRaw(m_frame.value / m_frame_count.value * m_frame_count.value);
            m_loop_count = m_loop_count + 1 < 0x7ffffffe ? m_loop_count + 1 : 0x7ffffffe;
        } else {
            m_frame = m_frame_count;
            m_loop_count = 1;
        }
    } else if (m_frame.value < 0) {
        if (m_loop) {
            m_frame += (-m_frame / m_frame_count + Fix::FromRaw(Fix::One())) * m_frame_count;
            m_loop_count = m_loop_count - 1 > 0 ? m_loop_count - 1 : 0;
        } else {
            m_frame = Fix::FromRaw(0);
            m_loop_count = 0;
        }
    }
}

void EmSpriteControl::calcCurrentKeyId() {
    int frame = m_frame.ToInt();
    for (;;) {
        if (m_keys[m_key_id].frame <= frame) {
            int next = m_key_id + 1;
            if (m_keys[next].frame > frame) return;
            m_key_id = next;
        } else {
            m_key_id--;
        }
        if (m_key_id <= 0) {
            m_key_id = 0;
            return;
        }
        if (m_key_id >= m_key_count - 1) {
            m_key_id = m_key_count - 1;
            return;
        }
    }
}

}  // namespace Eva
}  // namespace XG
