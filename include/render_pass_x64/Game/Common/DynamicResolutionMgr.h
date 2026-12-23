#pragma once
// XG::Game::Common::DynamicResolutionMgr: picks a render resolution level per
// screen from the measured GPU load. Level 0 is the full resolution; each
// level above it is smaller.
#include <algorithm>
#include <intrin.h>
#include "XG/Api.h"

namespace XG {
namespace Game {
namespace Common {

class RENDERPASS_API DynamicResolutionMgr {
public:
    enum { LEVEL_NUM_MAX = 100, SCREEN_NUM = 3 };

    struct Parameters {
        Parameters();

        unsigned int level_num;                // 0x000
        unsigned int widths[LEVEL_NUM_MAX];    // 0x004
        unsigned int heights[LEVEL_NUM_MAX];   // 0x194
        float frame_rate;                      // 0x324 target frames per second
        float upper_load_ratio;                // 0x328 load per frame above which the level rises
        float lower_load_ratio;                // 0x32c load per frame below which the level falls
        float max_level_step;                  // 0x330 most levels one update may rise
        float level_down_step;                 // 0x334 how far one update falls
        unsigned int min_level;                // 0x338
        unsigned int max_level;                // 0x33c
        float appended_load_scale;             // 0x340 weight of AppendNextLoad units

        bool operator==(const Parameters& other) const {
            if (level_num != other.level_num || frame_rate != other.frame_rate ||
                upper_load_ratio != other.upper_load_ratio || lower_load_ratio != other.lower_load_ratio ||
                max_level_step != other.max_level_step || level_down_step != other.level_down_step ||
                min_level != other.min_level || max_level != other.max_level) {
                return false;
            }
            for (unsigned int i = 0; i < level_num; ++i) {
                if (widths[i] != other.widths[i] || heights[i] != other.heights[i]) return false;
            }
            return true;
        }
    };

    DynamicResolutionMgr() throw();
    ~DynamicResolutionMgr() {}  // exported; it also suppresses the move assignment

    void SetParameters(const Parameters& params);
    void GetParameters(Parameters& params) const;

    void SetUpdateEnable(int enable, unsigned int screen) { m_screens[screen].update_enable = enable; }
    int IsUpdateEnable(unsigned int screen) const { return m_screens[screen].update_enable; }
    void AppendNextLoad(unsigned int load, unsigned int screen);
    void ResetLevel(unsigned int screen, int reset_to_top);
    void Update(unsigned int screen);

    unsigned int GetCurrentLevel(unsigned int screen) const { return m_screens[screen].level; }
    unsigned int GetPreviousLevel(unsigned int screen) const { return m_screens[screen].previous_level; }
    void GetCurrentResolution(unsigned int& width, unsigned int& height, unsigned int screen) const {
        width = m_screens[screen].width;
        height = m_screens[screen].height;
    }
    // The resolution of a level, divided by divisor and rounded up to even.
    void GetResolution(unsigned int& width, unsigned int& height, unsigned int level, unsigned int divisor) const {
        if (divisor) {
            unsigned int index = level < m_params.level_num - 1 ? level : m_params.level_num - 1;
            width = (std::max)(1u, m_params.widths[index] / divisor);
            height = (std::max)(1u, m_params.heights[index] / divisor);
            width = roundUpEven(width);
            height = roundUpEven(height);
        }
    }

private:
    struct Screen {
        float level_f;                // 0x00
        unsigned int level;           // 0x04
        unsigned int previous_level;  // 0x08
        unsigned int width;           // 0x0c
        unsigned int height;          // 0x10
        unsigned int next_load;       // 0x14 added from other threads
        int update_enable;            // 0x18
    };

    static unsigned int roundUpEven(unsigned int value) { return value & 1 ? value + 1 : value; }

    // Pixels of level `to` over pixels of level `from`.
    float calcLoadScale(unsigned int from, unsigned int to) const {
        if (from == m_params.level_num - 1) return 1.0f;
        unsigned int from_width, from_height, to_width, to_height;
        GetResolution(from_width, from_height, from, 1);
        GetResolution(to_width, to_height, to, 1);
        float from_pixels = (float)(from_width * from_height);
        return (float)(to_width * to_height) / (from_pixels > 1.0f ? from_pixels : 1.0f);
    }
    float calcNextLevelDiff(float load, float upper_load, unsigned int level) const;

    Parameters m_params;            // 0x000
    Screen m_screens[SCREEN_NUM];   // 0x344
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
