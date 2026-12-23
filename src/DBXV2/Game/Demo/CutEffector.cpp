#include "XG/Heap.h"
#include <cstring>
#include <list>
#include <string>
#include "Game/Demo/CutEffector.h"
#include "Game/Demo/CutTexture.h"

namespace XG { namespace Game {
namespace Common { void MixColor(unsigned int& output, const unsigned int& to, float ratio); }
namespace Demo {

void CutTexture::AddColorEffect(const char* name, const unsigned int& from, const unsigned int& to, int frames) {
    for (auto& item : m_items) {
        if (item.m_name.length() > 0 && std::strcmp(item.m_name.c_str(), name) == 0)
            item.m_effects.push_back(XG_NEW CutEffectColor(from, to, frames));
    }
}

void CutTexture::AddMoveEffect(const char* name, const Eva::EmVector& from, const Eva::EmVector& to, int frames) {
    for (auto& item : m_items) {
        if (item.m_name.length() > 0 && std::strcmp(item.m_name.c_str(), name) == 0)
            item.m_effects.push_back(XG_NEW CutEffectMove(from, to, frames));
    }
}

void CutTexture::AddScaleEffect(const char* name, float fromX, float fromY, float toX, float toY, int frames) {
    for (auto& item : m_items) {
        if (item.m_name.length() > 0 && std::strcmp(item.m_name.c_str(), name) == 0)
            item.m_effects.push_back(XG_NEW CutEffectScale(fromX, fromY, toX, toY, frames));
    }
}

void CutTexture::AddUVEffect(const char* name, const Eva::EmRectFloat& from, const Eva::EmRectFloat& to, int frames) {
    for (auto& item : m_items) {
        if (item.m_name.length() > 0 && std::strcmp(item.m_name.c_str(), name) == 0)
            item.m_effects.push_back(XG_NEW CutEffectUV(from, to, frames));
    }
}

int CutEffectColor::Update(float seconds, CutTextureDraw* target) {
    if (m_frames <= 0) return 0;
    const float ratio = m_ratio;
    if (ratio >= 1.0f) { target->m_color = m_to; return 0; }
    target->m_color = m_from;
    Common::MixColor(target->m_color, m_to, ratio);
    m_elapsed += seconds * 60.0f;
    m_ratio = m_elapsed / static_cast<float>(m_frames);
    return 1;
}

int CutEffectMove::Update(float seconds, CutTextureDraw* target) {
    if (m_frames <= 0) return 0;
    if (m_ratio >= 1.0f) { target->m_position = m_to; return 0; }
    Eva::EmVector position = m_to;
    position.v = _mm_sub_ps(position.v, m_from.v);
    position.v = _mm_mul_ps(position.v, _mm_set1_ps(m_ratio));
    target->m_position.v = _mm_add_ps(position.v, m_from.v);
    m_elapsed += seconds * 60.0f;
    m_ratio = m_elapsed / static_cast<float>(m_frames);
    return 1;
}

int CutEffectScale::Update(float seconds, CutTextureDraw* target) {
    if (m_frames <= 0) return 0;
    if (m_ratio >= 1.0f) { target->m_scaleX = m_to_x; target->m_scaleY = m_to_y; return 0; }
    target->m_scaleX = (m_to_x - m_from_x) * m_ratio + m_from_x;
    target->m_scaleY = (m_to_y - m_from_y) * m_ratio + m_from_y;
    m_elapsed += seconds * 60.0f;
    m_ratio = m_elapsed / static_cast<float>(m_frames);
    return 1;
}

int CutEffectUV::Update(float seconds, CutTextureDraw* target) {
    if (m_frames <= 0) return 0;
    if (m_ratio >= 1.0f) { target->m_uv = m_to; return 0; }
    target->m_uv.left = (m_to.left - m_from.left) * m_ratio + m_from.left;
    target->m_uv.top = (m_to.top - m_from.top) * m_ratio + m_from.top;
    target->m_uv.right = (m_to.right - m_from.right) * m_ratio + m_from.right;
    target->m_uv.bottom = (m_to.bottom - m_from.bottom) * m_ratio + m_from.bottom;
    m_elapsed += seconds * 60.0f;
    m_ratio = m_elapsed / static_cast<float>(m_frames);
    return 1;
}
}}}
