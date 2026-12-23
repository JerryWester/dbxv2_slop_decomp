#include <windows.h>
#include "Eva/EmMaterialImpl.h"

namespace XG {
namespace Eva {

unsigned int EmContextParameter::GetEnableNum() {
    unsigned int count = 0;
    for (unsigned int i = 0; i < 4; ++i)
        if (IsTextureFilter(i)) ++count;
    for (unsigned int i = 0; i < 4; ++i)
        if (IsMipMapLod(i)) ++count;
    if (IsBackFace()) ++count;
    if (IsTwoSidedRender()) ++count;
    if (IsAlphaTest()) ++count;
    if (IsAlphaBlend()) ++count;
    if (IsAlphaBlend()) ++count;  // AlphaBlendType
    if (IsZTestMask()) ++count;
    if (IsZWriteMask()) ++count;
    if (IsGlare()) ++count;
    if (IsNoEdge()) ++count;
    if (IsShimmer()) ++count;
    if (IsBlur()) ++count;
    if (IsLowRez()) ++count;
    if (IsLowRezSmoke()) ++count;
    if (IsAlphaSortMask()) ++count;
    for (unsigned int i = 0; i < 8; ++i) {
        if (IsCustomFlag(i)) {
            ++count;
            break;
        }
    }
    for (unsigned int i = 0; i < 20; ++i) {
        if (IsAnimationChannel(i)) {
            ++count;
            break;
        }
    }
    if (IsBillboard()) ++count;
    if (IsBillboard()) ++count;  // BillboardType
    return count;
}

// Record names, 32 bytes each (dat_18010ffa0).
extern const char g_context_parameter_names[26][32];

enum ContextParameterName {
    NAME_BACK_FACE,
    NAME_TWO_SIDED_RENDER,
    NAME_ALPHA_TEST,
    NAME_ALPHA_BLEND,
    NAME_ALPHA_BLEND_TYPE,
    NAME_Z_TEST_MASK,
    NAME_Z_WRITE_MASK,
    NAME_GLARE,
    NAME_NO_EDGE,
    NAME_SHIMMER,
    NAME_BLUR,
    NAME_LOW_REZ,
    NAME_LOW_REZ_SMOKE,
    NAME_ALPHA_SORT_MASK,
    NAME_TEXTURE_FILTER0,
    NAME_MIP_MAP_LOD0 = NAME_TEXTURE_FILTER0 + 4,
    NAME_ANIMATION_CHANNEL = NAME_MIP_MAP_LOD0 + 4,
    NAME_BILLBOARD,
    NAME_BILLBOARD_TYPE,
    NAME_CUSTOM_FLAG,
};

static __forceinline unsigned short SwapBytes(unsigned short value) {
    return static_cast<unsigned short>((value >> 8) | (value << 8));
}

static __forceinline unsigned int SwapBytes(unsigned int value) {
    return (value >> 24) | ((value >> 8) & 0xff00) | ((value << 8) & 0xff0000) | (value << 24);
}

static __forceinline void WriteName(void* file, int name) {
    DWORD written;
    WriteFile(file, g_context_parameter_names[name], 32, &written, nullptr);
}

static __forceinline void WriteU16(void* file, unsigned short value, int swap) {
    if (swap) value = SwapBytes(value);
    DWORD written;
    WriteFile(file, &value, sizeof(value), &written, nullptr);
}

static __forceinline void WriteU32(void* file, unsigned int value, int swap) {
    if (swap) value = SwapBytes(value);
    DWORD written;
    WriteFile(file, &value, sizeof(value), &written, nullptr);
}

static __forceinline void WriteF32(void* file, float value, int swap) {
    if (swap) *reinterpret_cast<unsigned int*>(&value) = SwapBytes(*reinterpret_cast<unsigned int*>(&value));
    DWORD written;
    WriteFile(file, &value, sizeof(value), &written, nullptr);
}

// Record header: name, type (1: integer, 0: float) and count (always 1).
static __forceinline void WriteHeader(void* file, int name, unsigned short type, int swap) {
    WriteName(file, name);
    WriteU16(file, type, swap);
    WriteU16(file, 1, swap);
}

int EmContextParameter::Save(void* file, int swap) {
    int count = 0;
    for (int name = NAME_TEXTURE_FILTER0; name < NAME_TEXTURE_FILTER0 + 4; ++name) {
        if (IsTextureFilter(name - NAME_TEXTURE_FILTER0)) {
            WriteHeader(file, name, 1, swap);
            WriteU32(file, m_texture_filter[name - NAME_TEXTURE_FILTER0], swap);
            ++count;
        }
    }
    for (int name = NAME_MIP_MAP_LOD0; name < NAME_MIP_MAP_LOD0 + 4; ++name) {
        if (IsMipMapLod(name - NAME_MIP_MAP_LOD0)) {
            WriteHeader(file, name, 0, swap);
            WriteF32(file, m_mip_map_lod[name - NAME_MIP_MAP_LOD0], swap);
            ++count;
        }
    }
    if (IsAlphaTest()) {
        WriteHeader(file, NAME_ALPHA_TEST, 1, swap);
        WriteU32(file, m_alpha_test_value, swap);
        ++count;
    }
    if (IsAlphaBlend()) {
        WriteHeader(file, NAME_ALPHA_BLEND, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
        if (IsAlphaBlend()) {
            WriteHeader(file, NAME_ALPHA_BLEND_TYPE, 1, swap);
            WriteU32(file, m_alpha_blend_type, swap);
            ++count;
        }
    }
    if (IsBackFace()) {
        WriteHeader(file, NAME_BACK_FACE, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
    }
    if (IsTwoSidedRender()) {
        WriteHeader(file, NAME_TWO_SIDED_RENDER, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
    }
    if (IsZTestMask()) {
        WriteHeader(file, NAME_Z_TEST_MASK, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
    }
    if (IsZWriteMask()) {
        WriteHeader(file, NAME_Z_WRITE_MASK, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
    }
    if (IsGlare()) {
        WriteHeader(file, NAME_GLARE, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
    }
    if (IsNoEdge()) {
        WriteHeader(file, NAME_NO_EDGE, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
    }
    if (IsShimmer()) {
        WriteHeader(file, NAME_SHIMMER, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
    }
    if (IsBlur()) {
        WriteHeader(file, NAME_BLUR, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
    }
    if (IsLowRez()) {
        WriteHeader(file, NAME_LOW_REZ, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
    }
    if (IsLowRezSmoke()) {
        WriteHeader(file, NAME_LOW_REZ_SMOKE, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
    }
    if (IsAlphaSortMask()) {
        WriteHeader(file, NAME_ALPHA_SORT_MASK, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
    }
    for (unsigned int i = 0; i < 8; ++i) {
        if (IsCustomFlag(i)) {
            WriteHeader(file, NAME_CUSTOM_FLAG, 1, swap);
            WriteU32(file, m_custom_flag, swap);
            ++count;
            break;
        }
    }
    for (unsigned int i = 0; i < 20; ++i) {
        if (IsAnimationChannel(i)) {
            WriteHeader(file, NAME_ANIMATION_CHANNEL, 1, swap);
            WriteU32(file, m_animation_channel, swap);
            ++count;
            break;
        }
    }
    if (IsBillboard()) {
        WriteHeader(file, NAME_BILLBOARD, 1, swap);
        WriteU32(file, 1, swap);
        ++count;
        if (IsBillboard()) {
            WriteHeader(file, NAME_BILLBOARD_TYPE, 1, swap);
            WriteU32(file, m_billboard_type, swap);
            ++count;
        }
    }
    return count;
}

}  // namespace Eva
}  // namespace XG
