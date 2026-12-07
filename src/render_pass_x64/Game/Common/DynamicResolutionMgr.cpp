// XG::Game::Common::DynamicResolutionMgr.
#include "Game/Common/DynamicResolutionMgr.h"
#include "GE/Device.h"

namespace XG {
namespace Game {
namespace Common {

DynamicResolutionMgr::Parameters::Parameters()
    : level_num(40),
      frame_rate(60.0f),
      upper_load_ratio(0.015f),
      lower_load_ratio(0.011f),
      max_level_step(5.0f),
      level_down_step(0.33f),
      min_level(0),
      max_level(39),
      appended_load_scale(1.0f / 6000.0f) {
    // 1920x1080 at level 0, 16x9 smaller at each level.
    for (unsigned int i = 0; i < LEVEL_NUM_MAX; ++i) {
        widths[i] = 1920 - 16 * i;
        heights[i] = 1080 - 9 * i;
    }
}

void DynamicResolutionMgr::GetParameters(Parameters& params) const { params = m_params; }

void DynamicResolutionMgr::AppendNextLoad(unsigned int load, unsigned int screen) {
    _InterlockedExchangeAdd(reinterpret_cast<volatile long*>(&m_screens[screen].next_load), load);
}

inline void DynamicResolutionMgr::ResetLevel(unsigned int screen, int reset_to_top) {
    unsigned int& level = m_screens[screen].level;
    if (reset_to_top) {
        m_screens[screen].previous_level = 0;
        level = 0;
    } else {
        level = level < m_params.min_level ? m_params.min_level
                : level > m_params.max_level ? m_params.max_level
                : level;
    }
    m_screens[screen].level_f = (float)level;
}

DynamicResolutionMgr::DynamicResolutionMgr() throw() {
    for (unsigned int i = 0; i < SCREEN_NUM; ++i) {
        m_screens[i].level_f = 0.0f;
        m_screens[i].level = 0;
        m_screens[i].previous_level = 0;
        m_screens[i].width = 0;
        m_screens[i].height = 0;
        m_screens[i].next_load = 0;
        m_screens[i].update_enable = 1;
    }
}

void DynamicResolutionMgr::SetParameters(const Parameters& params) {
    if (m_params.level_num == params.level_num && m_params.frame_rate == params.frame_rate &&
        m_params.upper_load_ratio == params.upper_load_ratio && m_params.lower_load_ratio == params.lower_load_ratio &&
        m_params.max_level_step == params.max_level_step && m_params.level_down_step == params.level_down_step &&
        m_params.min_level == params.min_level && m_params.max_level == params.max_level) {
        unsigned int i = 0;
        const unsigned int* w = params.widths;
        for (; i < m_params.level_num; ++i, ++w) {
            if (m_params.widths[i] != *w || m_params.heights[i] != w[LEVEL_NUM_MAX]) break;
        }
        if (i >= m_params.level_num) return;
    }

    m_params = params;
    m_params.level_num = m_params.level_num > 1 ? m_params.level_num : 1;
    m_params.max_level_step = m_params.max_level_step > 0.0f ? m_params.max_level_step : 0.0f;
    m_params.level_down_step = m_params.level_down_step > 0.0f ? m_params.level_down_step : 0.0f;
    unsigned int last = m_params.level_num - 1;
    m_params.min_level = m_params.min_level < last ? m_params.min_level : last;
    m_params.max_level = m_params.max_level < last ? m_params.max_level : last;
    m_params.upper_load_ratio =
        m_params.lower_load_ratio > m_params.upper_load_ratio ? m_params.lower_load_ratio : m_params.upper_load_ratio;
    for (unsigned int i = 0; i < SCREEN_NUM; ++i) ResetLevel(i, 0);
}

void DynamicResolutionMgr::Update(unsigned int screen) {
    Screen& s = m_screens[screen];
    if (!s.update_enable) return;

    float load = GE::Engine::GetInstance()->GetGpuFrameTime() + (float)s.next_load * m_params.appended_load_scale;
    _InterlockedExchange(reinterpret_cast<volatile long*>(&s.next_load), 0);
    float frame_time = 60.0f / m_params.frame_rate;
    float upper_load = frame_time * m_params.upper_load_ratio;
    float lower_load = frame_time * m_params.lower_load_ratio;
    if (load > upper_load) {
        s.level_f = calcNextLevelDiff(load, upper_load, s.level) + s.level_f;
    } else if (lower_load > load) {
        s.level_f = s.level_f - m_params.level_down_step;
    }

    float level_f = s.level_f;
    if (level_f < 0.0f) {
        level_f = 0.0f;
    } else {
        float last = (float)(m_params.level_num - 1);
        level_f = last < level_f ? last : level_f;
    }
    s.level_f = level_f;
    float min_level = (float)m_params.min_level;
    if (!(level_f < min_level)) {
        float max_level = (float)m_params.max_level;
        min_level = max_level < level_f ? max_level : level_f;
    }
    s.previous_level = s.level;
    s.level_f = min_level;
    s.level = (unsigned int)min_level;
    GetResolution(s.width, s.height, s.level, 1);
}

float DynamicResolutionMgr::calcNextLevelDiff(float load, float upper_load, unsigned int level) const {
    float diff = 0.0f;
    if (level == m_params.level_num - 1) return 0.0f;
    if (!(load - upper_load > 0.0f)) return 0.0f;
    float ratio = load / (upper_load > 1e-7f ? upper_load : 1e-7f);
    ratio = ratio > 1e-7f ? ratio : 1e-7f;
    for (unsigned int next = level + 1; next < m_params.level_num; ++next) {
        unsigned int from_width, from_height, to_width, to_height;
        GetResolution(from_width, from_height, level, 1);
        GetResolution(to_width, to_height, next, 1);
        float from_pixels = (float)(from_width * from_height);
        float scale = (float)(to_height * to_width) / (from_pixels > 1.0f ? from_pixels : 1.0f) * ratio;
        diff = (float)(next - level);
        if (!(scale > 1.0f)) break;
        if (diff > m_params.max_level_step) break;
    }
    return diff;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
