#pragma once
// XG::DynToon::DynToonLine: one line of a toon ramp, a list of tones.
// Minimal for now: DynToonLine is its own unit.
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

// GUESS: field name; the default is 1.
struct DynToonRegulationParam {
    DynToonRegulationParam() : mode(1) {}
    int mode;
};

class RENDERPASS_API DynToonLine {
public:
    DynToonLine() {}
    DynToonLine(const DynToonLine& other);
    ~DynToonLine() {}
    DynToonLine& operator=(const DynToonLine& other);

    int GetNumberOfTones() const { return (int)m_tones.size(); }

    void EstimateVertexDataSize(unsigned int* size, unsigned int* count, unsigned int* vertex_size) const;
    void CreateVertexData(Eva::EmDUtilVertexPCU0* dst, unsigned int size, unsigned int x, unsigned int width,
                          unsigned int height, float u_scale, float v_scale, int enable,
                          Eva::EmColor32 color) const;
    int Regulate(const DynToonRegulationParam* param);

private:
    std::vector<DynToonTone> m_tones;  // 0x00
};

// Free helpers of the DynToon vertex data.
void GetDegeneratedVertexDataSize(unsigned int* size, unsigned int* count);
unsigned int GetVertexSize();

}  // namespace DynToon
}  // namespace XG
