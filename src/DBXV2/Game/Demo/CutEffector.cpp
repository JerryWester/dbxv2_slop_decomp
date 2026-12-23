#include "XG/Heap.h"
#include <cstring>
#include <list>
#include <string>
#include "Game/Demo/CutEffector.h"

namespace XG { namespace Game {
namespace Common { void MixColor(unsigned int& output, const unsigned int& to, float ratio); }
namespace Demo {

// Views proved by this unit's call sites. No original instances are inspected
// or constructed through them. CutTexture's own bodies belong to the next claim.
struct CutEffectOutputView {
    unsigned char unknown00[0x10];
    float position[4];
    Eva::EmRectFloat uv;
    unsigned int color;
    float scale_x;
    float scale_y;
};
struct CutEffectTargetRecordView {
    std::string name;
    unsigned char unknown20[0x58];
    std::list<CutEffector*> effects;  // +0x78 in the value, +0x88 in its list node
};
struct CutEffectOwnerView {
    unsigned char unknown00[0x20];
    std::list<CutEffectTargetRecordView> targets;
};
static_assert(sizeof(CutEffectOutputView) == 0x3c, "observed output prefix");
static_assert(sizeof(CutEffectTargetRecordView) == 0x88, "observed record prefix");
static_assert(sizeof(CutEffectOwnerView) == 0x30, "observed owner prefix");

void sub_140387e40(void* owner, const char* name, const unsigned int& from, const unsigned int& to, int frames) {
    CutEffectOwnerView* view = static_cast<CutEffectOwnerView*>(owner);
    for (auto& target : view->targets) {
        if (target.name.length() > 0 && std::strcmp(target.name.c_str(), name) == 0)
            target.effects.push_back(XG_NEW CutEffectColor(from, to, frames));
    }
}

void sub_140388600(void* owner, const char* name, const Eva::EmVector& from, const Eva::EmVector& to, int frames) {
    CutEffectOwnerView* view = static_cast<CutEffectOwnerView*>(owner);
    for (auto& target : view->targets) {
        if (target.name.length() > 0 && std::strcmp(target.name.c_str(), name) == 0)
            target.effects.push_back(XG_NEW CutEffectMove(from, to, frames));
    }
}

void sub_1403887c0(void* owner, const char* name, float from_x, float from_y, float to_x, float to_y, int frames) {
    CutEffectOwnerView* view = static_cast<CutEffectOwnerView*>(owner);
    for (auto& target : view->targets) {
        if (target.name.length() > 0 && std::strcmp(target.name.c_str(), name) == 0)
            target.effects.push_back(XG_NEW CutEffectScale(from_x, from_y, to_x, to_y, frames));
    }
}

void sub_140388970(void* owner, const char* name, const Eva::EmRectFloat& from, const Eva::EmRectFloat& to, int frames) {
    CutEffectOwnerView* view = static_cast<CutEffectOwnerView*>(owner);
    for (auto& target : view->targets) {
        if (target.name.length() > 0 && std::strcmp(target.name.c_str(), name) == 0)
            target.effects.push_back(XG_NEW CutEffectUV(from, to, frames));
    }
}

int CutEffectColor::Update(float seconds, CutTexture* target) {
    if (m_frames <= 0) return 0;
    CutEffectOutputView* output = reinterpret_cast<CutEffectOutputView*>(target);
    const float ratio = m_ratio;
    if (ratio < 1.0f) {
        output->color = m_from;
        Common::MixColor(output->color, m_to, ratio);
        m_elapsed += seconds * 60.0f;
        m_ratio = m_elapsed / static_cast<float>(m_frames);
        return 1;
    }
    output->color = m_to;
    return 0;
}

int CutEffectMove::Update(float seconds, CutTexture* target) {
    if (m_frames <= 0) return 0;
    CutEffectOutputView* output = reinterpret_cast<CutEffectOutputView*>(target);
    if (m_ratio >= 1.0f) { std::memcpy(output->position, &m_to, sizeof(m_to)); return 0; }
    Eva::EmVector position = m_to - m_from;
    position.v = _mm_mul_ps(position.v, _mm_set1_ps(m_ratio));
    position = position + m_from;
    std::memcpy(output->position, &position, sizeof(position));
    m_elapsed += seconds * 60.0f;
    m_ratio = m_elapsed / static_cast<float>(m_frames);
    return 1;
}

int CutEffectScale::Update(float seconds, CutTexture* target) {
    if (m_frames <= 0) return 0;
    CutEffectOutputView* output = reinterpret_cast<CutEffectOutputView*>(target);
    if (m_ratio >= 1.0f) { output->scale_x = m_to_x; output->scale_y = m_to_y; return 0; }
    output->scale_x = (m_to_x - m_from_x) * m_ratio + m_from_x;
    output->scale_y = (m_to_y - m_from_y) * m_ratio + m_from_y;
    m_elapsed += seconds * 60.0f;
    m_ratio = m_elapsed / static_cast<float>(m_frames);
    return 1;
}

int CutEffectUV::Update(float seconds, CutTexture* target) {
    if (m_frames <= 0) return 0;
    CutEffectOutputView* output = reinterpret_cast<CutEffectOutputView*>(target);
    if (m_ratio >= 1.0f) { output->uv = m_to; return 0; }
    output->uv.left = (m_to.left - m_from.left) * m_ratio + m_from.left;
    output->uv.top = (m_to.top - m_from.top) * m_ratio + m_from.top;
    output->uv.right = (m_to.right - m_from.right) * m_ratio + m_from.right;
    output->uv.bottom = (m_to.bottom - m_from.bottom) * m_ratio + m_from.bottom;
    m_elapsed += seconds * 60.0f;
    m_ratio = m_elapsed / static_cast<float>(m_frames);
    return 1;
}
}}}
