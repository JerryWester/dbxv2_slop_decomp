#include "Game/Common/CharaAnimation.h"
#include <cstring>
#include <new>
#include "XG/Heap.h"

namespace XG {
namespace Game {

const char* GetCharaNodeSlotName(int slot);  // 0x14028ff20

namespace Common {

CharaAnimation::CharaAnimation(void* resource)
    : m_current(nullptr), m_unknown10(nullptr), m_frame78(0.0f), m_blend7c(1.0f), m_loopCount80(0), m_speed84(1.0f),
      m_loopStart88(-1.0f), m_loopEnd8c(-1.0f), m_holdFrame90(0.0f), m_holdStart94(0.0f), m_holdBase98(0.0f),
      m_hold9c(-1.0f), m_holdUntila0(-1.0f), m_flagsa4(0), m_unk134(1.0f) {
    std::memset(m_sequencers, 0, sizeof(m_sequencers));
    if (resource != nullptr) {
        m_sequencers[0] = Eva::CreateAnimationSequencer(static_cast<const Eva::EAN_HEADER*>(resource));
        m_current = m_sequencers[0];
        for (int i = 0; i < NODE_NUM; ++i) m_nodeIndicesa8[i] = m_current->FindNodeIndex(GetCharaNodeSlotName(i));
    }
}

CharaAnimation::~CharaAnimation() {
    for (int i = 0; i < 2; ++i) {
        if (m_sequencers[i] != nullptr) {
            delete m_sequencers[i];
            m_sequencers[i] = nullptr;
        }
    }
}

void CharaAnimation::Stop() {
    m_flagsa4 &= ~FLAG_PLAYING;
    m_previous = m_play;
    m_flagsa4 |= FLAG_FINISHED;
}

int CharaAnimation::IsLoop() const {
    if (m_loopStart88 < 0.0f && m_play.loop_start < 0.0f) return 0;
    return 1;
}

void CharaAnimation::Play(const PlayParameter& parameter) {
    if (!(parameter.flags & PLAY_FLAG_KEEP_FRAME)) m_frame78 = parameter.start;
    m_current->SetId(parameter.id);
    m_current->SetFrame(m_frame78);
    m_previous = m_play;
    m_play = parameter;
    if (m_play.end < 0.0f) m_play.end = m_current->GetFrameNum();
    if (m_play.loop_end < 0.0f) m_play.loop_end = m_play.end;
    if (m_play.flags & 0x10) {
        m_play.flags &= ~0x1c27;
    } else if (m_play.flags & 0x40) {
        m_play.flags &= ~0x802;
    }
    m_blend7c = parameter.blend;
    m_flagsa4 &= ~FLAG_FINISHED;
    m_loopCount80 = 0;
    m_flagsa4 |= FLAG_PLAYING | FLAG_STARTED;
    m_speed84 = 1.0f;
    m_holdFrame90 = 0.0f;
    m_holdStart94 = 0.0f;
    m_holdBase98 = 0.0f;
    m_hold9c = -1.0f;
    m_holdUntila0 = -1.0f;
}

void CharaAnimation::Play(int id, float frame) {
    if (m_current == nullptr) return;
    m_current->SetId(id);
    m_current->SetFrame(frame);
    m_previous = m_play;
    // Constructed in place: an assignment would go through a temporary.
    new (&m_play) PlayParameter;
    m_play.start = frame;
    m_play.id = id;
    m_play.end = m_current->GetFrameNum();
    m_flagsa4 &= ~(FLAG_FINISHED | FLAG_UPDATED);
    m_flagsa4 |= FLAG_PLAYING | FLAG_STARTED;
    m_frame78 = frame;
    m_blend7c = 1.0f;
    m_loopCount80 = 0;
    m_speed84 = 1.0f;
    m_holdFrame90 = 0.0f;
    m_holdStart94 = 0.0f;
    m_holdBase98 = 0.0f;
    m_hold9c = -1.0f;
    m_holdUntila0 = -1.0f;
}

void CharaAnimation::SetFrame(float frame) {
    m_current->SetFrame(frame);
    m_frame78 = frame;
    m_blend7c = 1.0f;
    m_holdFrame90 = 0.0f;
    m_holdStart94 = 0.0f;
    m_holdBase98 = 0.0f;
    m_hold9c = -1.0f;
    m_holdUntila0 = -1.0f;
}

void CharaAnimation::SetSequencer(Eva::AnimationSequencer* sequencer) {
    m_current = m_sequencers[0];
    if (sequencer != nullptr) m_current = sequencer;
}

void CharaAnimation::SetHold(int enable, float start, float end) {
    m_holdFrame90 = 0.0f;
    if (enable) {
        m_holdStart94 = start;
        m_holdBase98 = start;
        m_hold9c = start;
        m_holdUntila0 = end > 0.0f ? end : m_play.loop_end;
    } else {
        m_holdStart94 = 0.0f;
        m_holdBase98 = 0.0f;
        m_hold9c = -1.0f;
        m_holdUntila0 = -1.0f;
    }
}

void CharaAnimation::SetLoop(int enable, float start, float end) {
    if (enable) {
        m_loopStart88 = start;
        m_loopEnd8c = end > 0.0f ? end : m_play.loop_end;
    } else {
        m_loopStart88 = -1.0f;
        m_loopEnd8c = -1.0f;
        m_loopCount80 = 0;
    }
}

int CharaAnimation::Calculate(float rate) {
    Update(rate);
    m_current->SetFrame(m_hold9c >= 0.0f && m_frame78 >= m_holdStart94 ? m_holdFrame90 : m_frame78);
    return m_current->Calculate();
}

void CharaAnimation::Update(float rate) {
    if (m_flagsa4 & FLAG_STARTED) {
        m_flagsa4 &= ~FLAG_STARTED;
        return;
    }
    m_flagsa4 |= FLAG_UPDATED;
    m_frame78 += rate * m_speed84 * m_play.speed;
    if (m_hold9c >= 0.0f && m_frame78 >= m_holdStart94) {
        m_holdFrame90 = m_frame78 - (m_holdBase98 - m_holdStart94);
        if (m_current->GetFrame() >= m_current->GetFrameNum()) {
            if (m_frame78 < m_holdUntila0) {
                m_holdFrame90 = m_holdStart94;
                m_holdBase98 = m_frame78;
            } else {
                m_holdFrame90 = 0.0f;
                m_holdStart94 = 0.0f;
                m_holdBase98 = 0.0f;
                m_hold9c = -1.0f;
                m_holdUntila0 = -1.0f;
            }
        }
    } else if (m_loopStart88 < 0.0f && m_play.loop_start < 0.0f) {
        if (m_frame78 >= m_play.end) {
            m_frame78 = m_play.end;
            m_flagsa4 |= FLAG_FINISHED;
        }
    } else {
        float end = m_loopStart88 >= 0.0f ? m_loopEnd8c : m_play.loop_end;
        while (m_frame78 >= end) {
            int count = m_frame78 > m_play.end ? static_cast<int>(m_frame78 / m_play.end) : 1;
            float length = m_loopStart88 >= 0.0f ? m_loopEnd8c - m_loopStart88 : m_play.loop_end - m_play.loop_start;
            ++m_loopCount80;
            float back = (count - 1) * m_play.end + length;
            if (back < 0.0f) back = 0.0f;
            m_frame78 -= back;
            if (back == 0.0f) break;
        }
    }
    m_blend7c += rate * m_play.blend_rate;
    if (m_blend7c > 1.0f) m_blend7c = 1.0f;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
