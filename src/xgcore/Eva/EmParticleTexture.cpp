#include "Eva/EmParticleEngine.h"
#include <utility>

// Which part of a texture a node shows: a fixed one, one that scrolls, or the
// frames of a flip book. GUESS: every name in this file.
namespace XG {
namespace Eva {

void EmParticleTexture::Initialize(const EMP_TEXTURE* data, const EmParticleRandom* random) {
    m_data = data;
    m_time.bits = 0;
    m_frame = 0;
    m_flags = 0;
    m_rect.Set(0.0f, 0.0f, 1.0f, 1.0f);
    switch (data->mode) {
    case EMP_TEXTURE::MODE_FIXED:
        setRect(data->rect);
        break;
    case EMP_TEXTURE::MODE_FRAMES: {
        short count = data->frames.count;
        if (count <= 0) {
            m_flags |= FLAG_FINISHED;
            break;
        }
        if (data->flags & EMP_TEXTURE::FLAG_RANDOM_FRAME) {
            m_frame = random->GetIndex(count);
            // With both flags the frame that was drawn stays.
            if (m_data->flags & EMP_TEXTURE::FLAG_LOOP) m_flags |= FLAG_FINISHED;
        }
        const EMP_TEXTURE_FRAME* frame = data->frames.GetFrame(m_frame);
        if (frame) setRect(frame->rect);
        break;
    }
    }
    if (data->flags & EMP_TEXTURE::FLAG_LOOP) m_flags |= FLAG_LOOP;
    if (data->mirror_x == EMP_TEXTURE::MIRROR_ALWAYS ||
        (data->mirror_x == EMP_TEXTURE::MIRROR_RANDOM && (random->source->GetInt() & 1))) {
        m_flags |= FLAG_MIRROR_X;
        mirrorX();
    }
    if (data->mirror_y == EMP_TEXTURE::MIRROR_ALWAYS ||
        (data->mirror_y == EMP_TEXTURE::MIRROR_RANDOM && (random->source->GetInt() & 1))) {
        m_flags |= FLAG_MIRROR_Y;
        mirrorY();
    }
    updateCorners();
}

// Shows the frame for the time that has passed.
void EmParticleTexture::UpdateFrame(const EmParticleFixed& step, const EmParticleRandom* random) {
    if (m_flags & FLAG_FINISHED) return;
    m_time += step;
    const EMP_TEXTURE_FRAME* frame = m_data->frames.GetFrame(m_frame);
    if (!frame) return;
    // As in the DLL: the length of this frame also counts for the ones that
    // are skipped.
    EmParticleFixed duration = EmParticleFixed::FromInt(frame->duration);
    if (m_time < duration) return;
    while (m_time >= duration) {
        m_time -= duration;
        if (m_data->flags & EMP_TEXTURE::FLAG_RANDOM_FRAME) {
            m_frame = random->GetIndex(m_data->frames.count);
        } else {
            ++m_frame;
            if (m_frame >= m_data->frames.count) {
                if (m_flags & FLAG_LOOP) {
                    m_frame = 0;
                } else {
                    m_frame = m_data->frames.count - 1;
                    m_flags |= FLAG_FINISHED;
                }
            }
        }
        frame = m_data->frames.GetFrame(m_frame);
    }
    setRect(frame->rect);
    if (m_flags & FLAG_MIRROR_X) mirrorX();
    if (m_flags & FLAG_MIRROR_Y) mirrorY();
    updateCorners();
}

// Moves the part by the speed of the texture.
void EmParticleTexture::UpdateScroll(const EmParticleFixed& step) {
    float x = step.ToFloat() * m_data->scroll_x;
    float y = step.ToFloat() * m_data->scroll_y;
    if (m_data->flags & EMP_TEXTURE::FLAG_TURNED) std::swap(x, y);
    if (m_flags & FLAG_MIRROR_X) x = -x;
    if (m_flags & FLAG_MIRROR_Y) y = -y;
    m_rect.x += x;
    m_rect.z += x;
    if (m_rect.x > 1.0f && m_rect.z > 1.0f) {
        m_rect.x -= 1.0f;
        m_rect.z -= 1.0f;
    } else if (m_rect.x < -1.0f && m_rect.z < -1.0f) {
        m_rect.x += 1.0f;
        m_rect.z += 1.0f;
    }
    m_rect.y += y;
    m_rect.w += y;
    if (m_rect.y > 1.0f && m_rect.w > 1.0f) {
        m_rect.y -= 1.0f;
        m_rect.w -= 1.0f;
    } else if (m_rect.y < -1.0f && m_rect.w < -1.0f) {
        m_rect.y += 1.0f;
        m_rect.w += 1.0f;
    }
    updateCorners();
}

}  // namespace Eva
}  // namespace XG
