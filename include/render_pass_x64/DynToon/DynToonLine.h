#pragma once
// XG::DynToon::DynToonLine: one line of a toon ramp, a list of tones. Each
// tone covers [start, end] of the line in one colour.
#include <algorithm>
#include <vector>
#include "XG/Api.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmSprite.h"

namespace XG {
namespace DynToon {

// GUESS: field names.
struct DynToonTone {
    float start;            // 0x00
    float end;              // 0x04
    Eva::EmColor32 color;   // 0x08
};

// GUESS: field name. mode != 0 regulates front to back, 0 back to front.
struct DynToonRegulationParam {
    DynToonRegulationParam() : mode(1) {}
    int mode;
};

class RENDERPASS_API DynToonLine {
public:
    typedef std::vector<DynToonTone> ToneList;

    DynToonLine() {}
    DynToonLine(const DynToonLine& other);
    DynToonLine& operator=(const DynToonLine& other);

    void CreateAddTone(const DynToonTone& tone) { m_tones.push_back(tone); }
    void CreateInsertTone(unsigned int index, const DynToonTone& tone) {
        if (m_tones.size() >= index) m_tones.insert(m_tones.begin() + index, tone);
    }
    void DeleteTone(unsigned int index) {
        if (m_tones.size() > index) m_tones.erase(m_tones.begin() + index);
    }
    void DeleteAllTones(int keep_memory) {
        if (keep_memory) {
            m_tones.clear();
        } else {
            ToneList empty;
            m_tones.swap(empty);
        }
    }

    int GetNumberOfTones() const { return (int)m_tones.size(); }
    void GetNthTone(DynToonTone& tone, unsigned int index) const {
        if (m_tones.size() > index) tone = m_tones[index];
    }
    void UpdateNthTone(unsigned int index, const DynToonTone& tone) {
        if (m_tones.size() > index) m_tones[index] = tone;
    }
    void OverwriteToneColor(unsigned int index, const DynToonTone& tone) {
        if (m_tones.size() > index) m_tones[index].color = tone.color;
    }
    void SwapTone(unsigned int a, unsigned int b) {
        if (m_tones.size() > a && m_tones.size() > b) {
            DynToonTone tmp;
            GetNthTone(tmp, a);
            UpdateNthTone(a, m_tones[b]);
            m_tones.at(b) = tmp;
        }
    }
    void SwapToneColor(unsigned int a, unsigned int b) {
        if (m_tones.size() > a && m_tones.size() > b) {
            Eva::EmColor32 tmp = m_tones[a].color;
            OverwriteToneColor(a, m_tones[b]);
            m_tones.at(b).color = tmp;
        }
    }
    ToneList::reverse_iterator ToneListRBegin() { return m_tones.rbegin(); }
    ToneList::reverse_iterator ToneListREnd() { return m_tones.rend(); }

    void EstimateVertexDataSize(unsigned int* size, unsigned int* count, unsigned int* vertex_size) const;
    void CreateVertexData(Eva::EmDUtilVertexPCU0* dst, unsigned int size, unsigned int x, unsigned int width,
                          unsigned int length, float u_scale, float v_scale, int use_color,
                          Eva::EmColor32 color) const;
    int Regulate(const DynToonRegulationParam* param);

protected:
    // Keeps the line's first tone at 0 and its last at 1.
    int regulateRangeEnds(const DynToonRegulationParam& param) {
        int changed = 0;
        if (m_tones.size()) {
            if (m_tones.front().start != 0.0f) {
                m_tones.front().start = 0.0f;
                changed = 1;
            }
            if (m_tones.back().end != 1.0f) {
                m_tones.back().end = 1.0f;
                changed = 1;
            }
        }
        return changed;
    }
    // Keeps [start, end] ordered and clear of the neighbouring tone [a, b].
    int regulateRangeInterference(float& start, float& end, float& a, float& b,
                                  const DynToonRegulationParam& param) {
        int changed = 0;
        if (param.mode) {
            float limit = a > b ? a : b;
            if (start < limit) {
                start = limit;
                changed = 1;
            }
            if (end < start) {
                end = start;
                changed = 1;
            }
        } else {
            float limit = a < b ? a : b;
            if (end > limit) {
                end = limit;
                changed = 1;
            }
            if (end < start) {
                start = end;
                changed = 1;
            }
        }
        return changed;
    }

private:
    ToneList m_tones;  // 0x00
};

// Free helpers of the DynToon vertex data (DynToonVertex.cpp).
void GetDegeneratedVertexDataSize(unsigned int* size, unsigned int* count);
unsigned int GetVertexSize();

}  // namespace DynToon
}  // namespace XG
