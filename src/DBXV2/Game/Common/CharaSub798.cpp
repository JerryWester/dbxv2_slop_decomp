#include "Game/Common/Chara.h"
#include "Eva/Animation.h"
#include <algorithm>

namespace XG {
namespace Game {
namespace Common {

CharaSub798::CharaSub798(void* animations, void* resource) : m_current08(nullptr), m_previous10(nullptr) {
    if (animations != nullptr) {
        m_current08 = Eva::CreateAnimationSequencer(static_cast<const Eva::EAN_HEADER*>(animations));
        m_previous10 = Eva::CreateAnimationSequencer(static_cast<const Eva::EAN_HEADER*>(animations));
    }
    m_unk00 = 0;
    m_blend18 = 0.0f;
    m_file20 = static_cast<const CharaLipFile*>(resource);
    m_shape3c = 0;
    m_frame44 = 0.0f;
    m_expression29 = -1;
    m_lastMouth2a = -1;
    m_lastExpression28 = -1;
    m_unk2c = -1;
    m_unk30 = -1.0f;
    m_unk34 = -1;
    m_mouth2b = -1;
    m_unk38 = -1.0f;
    m_unk1c = 2;
    m_line40 = -1;
    m_speed48 = 0.4f;
    m_isOver4c = 0;
    m_closedMouth50 = 0;
    m_closedSpeed54 = 0.15f;
    m_endAnimation58 = -1;
    m_endSpeed5c = 0.15f;
}

CharaSub798::~CharaSub798() {
    if (m_current08 != nullptr) {
        delete m_current08;
        m_current08 = nullptr;
    }
    if (m_previous10 != nullptr) {
        delete m_previous10;
        m_previous10 = nullptr;
    }
}

float CharaSub798::Func0220() {
    if (m_line40 >= 0) return m_frame44;
    return 0.0f;
}

int CharaSub798::Func0230() { return m_line40 >= 0; }

void CharaSub798::Func0240(Eva::AnimationSequencer* sequencer) {
    if (m_current08 != nullptr) m_current08->Copy(sequencer);
    if (m_previous10 != nullptr) m_previous10->Copy(sequencer);
}

void CharaSub798::Func0280(float frame) {
    if (m_line40 >= 0) m_frame44 = frame;
}

inline float Saturate(float value) {
    value = value > 0.0f ? value : 0.0f;
    return value < 1.0f ? value : 1.0f;
}

inline void CharaSub798::Reset() {
    m_frame44 = 0.0f;
    m_line40 = -1;
    m_shape3c = 0;
    m_blend18 = 1.0f;
    m_isOver4c = 0;
    m_endAnimation58 = -1;
    m_endSpeed5c = 0.15f;
}

void CharaSub798::Func0290(int id) {
    if (id < 0) {
        Reset();
        return;
    }
    if (m_file20 != nullptr && m_file20->line_num > id) m_line40 = id;
    m_frame44 = 0.0f;
}

void CharaSub798::Func02E0(int animation, float speed) {
    if (m_current08 != nullptr && static_cast<int>(m_current08->GetAnimationNum()) > animation) {
        m_endAnimation58 = animation;
        m_endSpeed5c = speed > 0.0f ? speed : 0.15f;
    }
}

void CharaSub798::Func0340(float value) {
    value = Saturate(value);
    if (value <= 0.0f) {
        m_speed48 = 0.4f;
    } else {
        m_speed48 = value;
    }
}

void CharaSub798::Func0370(float value) {
    value = Saturate(value);
    if (value <= 0.0f) {
        m_closedSpeed54 = 0.15f;
    } else {
        m_closedSpeed54 = value;
    }
}

void CharaSub798::Func03A0(int kind) {
    if (kind >= 0 && kind <= 5) m_closedMouth50 = kind;
}

// The expression of a line at a frame, 0 without one.
inline int CharaSub798::GetExpression(int id, float frame) {
    if (m_file20 == nullptr) return 0;
    if (m_file20->line_num <= id) return 0;
    const CharaLipLine* line = m_file20->sub_1402c5470() + id;
    if (line->key_num <= 0) return 0;
    const int num = line->key_num;
    int index = num - 1;
    if (static_cast<float>(line->sub_1402c5490(m_file20)[num - 1].frame - 1) > frame) {
        index = FindKey(line, frame, -1);
    }
    const CharaLipKey& key = line->sub_1402c5490(m_file20)[index];
    return key.expression;
}

// The mouth of a line at a frame, 0 without one.
inline int CharaSub798::GetMouth(int id, float frame) {
    if (m_file20 == nullptr) return 0;
    if (m_file20->line_num <= id) return 0;
    const CharaLipLine* line = m_file20->sub_1402c5470() + id;
    if (line->key_num <= 0) return 0;
    const int num = line->key_num;
    int index = num - 1;
    if (static_cast<float>(line->sub_1402c5490(m_file20)[num - 1].frame - 1) > frame) {
        index = FindKey(line, frame, -1);
    }
    const CharaLipKey& key = line->sub_1402c5490(m_file20)[index];
    return key.mouth;
}

void CharaSub798::Func03B0(float dt) {
    int expression = m_shape3c / MOUTH_NUM;
    int mouth = m_shape3c % MOUTH_NUM;
    if (m_line40 >= 0) {
        if (m_isOver4c) {
            if (m_blend18 >= 1.0f && !(m_unk00 & FLAG_KEEP)) Reset();
        } else {
            expression = GetExpression(m_line40, m_frame44);
            mouth = GetMouth(m_line40, m_frame44);
            m_frame44 += dt * 60.0f;
            const float end = static_cast<float>(Func0720(static_cast<unsigned short>(m_line40)));
            if (m_frame44 > end) {
                m_frame44 = end;
                m_shape3c = 0;
                expression = m_shape3c / MOUTH_NUM;
                mouth = m_shape3c % MOUTH_NUM;
                m_speed48 = 0.15f;
                m_isOver4c = 1;
            }
        }
    }
    float speed = m_speed48;
    if (mouth == 0) {
        mouth = m_closedMouth50;
        speed = m_closedSpeed54;
    }
    if (m_isOver4c && m_endAnimation58 >= 0) {
        speed = m_endSpeed5c;
        expression = 0;
        mouth = m_endAnimation58;
    }
    Eva::AnimationSequencer* current = m_current08;
    m_lastMouth2a = m_mouth2b;
    m_lastExpression28 = m_expression29;
    m_mouth2b = static_cast<signed char>(mouth);
    m_expression29 = static_cast<signed char>(expression);
    const int shownMouth = m_mouth2b;
    const int shownExpression = m_expression29;
    if (shownMouth != m_lastMouth2a || shownExpression != m_lastExpression28) {
        if (m_previous10 != nullptr) {
            m_previous10->Copy(current);
            m_blend18 = 0.0f;
        }
        current->SetId(shownMouth + shownExpression * MOUTH_NUM);
        current->SetFrame(0.0f);
    }
    current->Calculate();
    if (m_previous10 != nullptr && m_blend18 < 1.0f && m_current08->GetId() != m_previous10->GetId()) {
        current->Calculate();
        m_blend18 += dt * 30.0f * speed;
        if (m_blend18 > 1.0f) {
            m_blend18 = 1.0f;
        } else {
            current->Lerp(m_previous10, 1.0f - m_blend18);
        }
    }
}

int CharaSub798::Func0720(unsigned short id) {
    const int index = id;
    if (m_file20 != nullptr && index < m_file20->line_num) {
        const CharaLipLine& line = m_file20->sub_1402c5470()[index];
        return line.frame_num;
    }
    return 0;
}

int CharaSub798::FindKey(const CharaLipLine* line, float frame, int hint) {
    if (m_file20 != nullptr && frame >= 1.0f) {
        int index = hint;
        if (index == -1) {
            index = line->key_num >> 1;
            int step = (line->key_num + 1) >> 1;
            while (step > 1) {
                const int half = step >> 1;
                const int start = line->sub_1402c5490(m_file20)[index].frame;
                index = frame >= static_cast<float>(start) ? index + half : index - half;
                step = (step + 1) >> 1;
            }
            const int start = line->sub_1402c5490(m_file20)[index].frame;
            return frame >= static_cast<float>(start) ? index : index - 1;
        }
        do {
            if (line->sub_1402c5490(m_file20)[index].frame > frame) {
                --index;
            } else if (line->sub_1402c5490(m_file20)[index + 1].frame > frame) {
                return index;
            } else {
                ++index;
            }
            if (index <= 0) return 0;
        } while (index < line->key_num - 1);
        return line->key_num - 1;
    }
    return 0;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
