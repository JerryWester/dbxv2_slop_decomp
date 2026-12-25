#include "Eva/EmShaderUtil.h"
#include "Afx/ProfileKey.h"
#include "Afx/Profile.h"

namespace XG {
namespace Eva {

namespace {

struct CBufferKeyPair {
    const char* size_key;
    const char* count_key;
};

const CBufferKeyPair kPsKeys[8] = {
    {"Graphics/CBufferLayout/PSCB0/Size", "Graphics/CBufferLayout/PSCB0/BufferCount"},
    {"Graphics/CBufferLayout/PSCB1/Size", "Graphics/CBufferLayout/PSCB1/BufferCount"},
    {"Graphics/CBufferLayout/PSCB2/Size", "Graphics/CBufferLayout/PSCB2/BufferCount"},
    {"Graphics/CBufferLayout/PSCB3/Size", "Graphics/CBufferLayout/PSCB3/BufferCount"},
    {"Graphics/CBufferLayout/PSCB4/Size", "Graphics/CBufferLayout/PSCB4/BufferCount"},
    {"Graphics/CBufferLayout/PSCB5/Size", "Graphics/CBufferLayout/PSCB5/BufferCount"},
    {"Graphics/CBufferLayout/PSCB6/Size", "Graphics/CBufferLayout/PSCB6/BufferCount"},
    {"Graphics/CBufferLayout/PSCB7/Size", "Graphics/CBufferLayout/PSCB7/BufferCount"},
};

const CBufferKeyPair kVsKeys[8] = {
    {"Graphics/CBufferLayout/VSCB0/Size", "Graphics/CBufferLayout/VSCB0/BufferCount"},
    {"Graphics/CBufferLayout/VSCB1/Size", "Graphics/CBufferLayout/VSCB1/BufferCount"},
    {"Graphics/CBufferLayout/VSCB2/Size", "Graphics/CBufferLayout/VSCB2/BufferCount"},
    {"Graphics/CBufferLayout/VSCB3/Size", "Graphics/CBufferLayout/VSCB3/BufferCount"},
    {"Graphics/CBufferLayout/VSCB4/Size", "Graphics/CBufferLayout/VSCB4/BufferCount"},
    {"Graphics/CBufferLayout/VSCB5/Size", "Graphics/CBufferLayout/VSCB5/BufferCount"},
    {"Graphics/CBufferLayout/VSCB6/Size", "Graphics/CBufferLayout/VSCB6/BufferCount"},
    {"Graphics/CBufferLayout/VSCB7/Size", "Graphics/CBufferLayout/VSCB7/BufferCount"},
};

}  // namespace

static_assert(sizeof(GE::ConstantBufferLayoutDesc) == 0x44, "ConstantBufferLayoutDesc size");

void EmShaderUtil::InitializeConstantBufferLayoutProfileToDefault(Afx::Profile& profile) {
    GE::ConstantBufferLayoutDesc desc;
    desc.vs[0].size = 0x28;
    desc.vs[0].buffer_count = 0x1000;
    desc.vs[1].size = 0x0d;
    desc.vs[1].buffer_count = 0x1000;
    desc.vs[2].size = 0x14;
    desc.vs[2].buffer_count = 0x1000;
    desc.vs[3].size = 0x1a;
    desc.vs[3].buffer_count = 0x1000;
    desc.vs[4].size = 0x48;
    desc.vs[4].buffer_count = 0x1000;
    desc.vs[5].size = 0x48;
    desc.vs[5].buffer_count = 0x1000;
    desc.vs[6].size = 0x0a;
    desc.vs[6].buffer_count = 0x1000;

    desc.ps[0].size = 0x0f;
    desc.ps[0].buffer_count = 0x1000;
    desc.ps[1].size = 0x01;
    desc.ps[1].buffer_count = 0x1000;
    desc.ps[2].size = 0x2e;
    desc.ps[2].buffer_count = 0x1000;
    desc.ps[3].size = 0x20;
    desc.ps[3].buffer_count = 0x1000;
    desc.ps[4].size = 0x24;
    desc.ps[4].buffer_count = 0x1000;

    desc.unk40 = 0x800;

    ChangeConstantBufferLayoutProfile(profile, desc);
}

void EmShaderUtil::ChangeConstantBufferLayoutProfile(Afx::Profile& profile,
                                                     const GE::ConstantBufferLayoutDesc& desc) {
    for (int i = 0; i < 8; ++i) {
        profile[kVsKeys[i].size_key].SetInt(desc.vs[i].size);
        profile[kVsKeys[i].count_key].SetInt(desc.vs[i].buffer_count);
    }
    for (int i = 0; i < 8; ++i) {
        profile[kPsKeys[i].size_key].SetInt(desc.ps[i].size);
        profile[kPsKeys[i].count_key].SetInt(desc.ps[i].buffer_count);
    }
}

void EmShaderUtil::GetConstantBufferLayoutProfile(GE::ConstantBufferLayoutDesc& desc,
                                                  const Afx::Profile& profile) {
    desc = GE::ConstantBufferLayoutDesc();
    for (int i = 0; i < 8; ++i) {
        desc.vs[i].size = static_cast<unsigned short>(profile[kVsKeys[i].size_key].GetInt());
        desc.vs[i].buffer_count = static_cast<unsigned short>(profile[kVsKeys[i].count_key].GetInt());
    }
    for (int i = 0; i < 8; ++i) {
        desc.ps[i].size = static_cast<unsigned short>(profile[kPsKeys[i].size_key].GetInt());
        desc.ps[i].buffer_count = static_cast<unsigned short>(profile[kPsKeys[i].count_key].GetInt());
    }
}

}  // namespace Eva
}  // namespace XG
