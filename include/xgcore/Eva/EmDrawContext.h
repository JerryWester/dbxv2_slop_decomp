#pragma once
#include "XG/Api.h"

namespace XG {
namespace GE { class DeviceWin32Dx11; class CommandList; }
namespace Eva {

enum EmPriorityScene { };
enum EmPriorityPass { };
enum EmPriorityUser { };
enum EmVshConst { };

class XGCORE_API EmGeDeviceContext {
public:
    GE::DeviceWin32Dx11* GetGeDevice();
    void PushPriority();
    void PopPriority();
    void SetPriorityScene(EmPriorityScene scene);
    void SetPrioritySubScene(unsigned int sub);
    void SetPriorityPass(EmPriorityPass pass);
    void ApplyPriority();
    void ApplyRenderTarget();
    void ResetRenderTarget();
    void SetVertexShaderConstantF(unsigned int reg, const float* data, unsigned int count);
};

class XGCORE_API EmDrawContext {
public:
    EmGeDeviceContext* GetGeDeviceContext();
    EmGeDeviceContext* GetGDC();
    void SetCommonMaterial(int index);
    void ApplyCommonMaterial(unsigned int flags);

    unsigned char m_unk000[0x8e8];
    unsigned int m_priority[4];  // 0x8e8  saved/restored by EmMaterial
    unsigned char m_unk8f8[0xc28 - 0x8f8];
    GE::CommandList* m_command_list;  // 0xc28
    unsigned int m_flags;             // 0xc30
};

}  // namespace Eva
}  // namespace XG

namespace XG {
namespace Eva {

class XGCORE_API EmDraw {
public:
    static EmDraw* GetInstance();
    EmDrawContext* GetContext(unsigned int index);
};

class XGCORE_API EmTask {
public:
    void* GetWork();
};

class EmTechnique;

class XGCORE_API EmTechniqueContainer {
public:
    static EmTechniqueContainer* GetInstance();

    void* m_unk00;
    EmTechnique** m_techniques;  // 0x08
};

class XGCORE_API EmCanvasPortfolio {
public:
    static EmCanvasPortfolio* GetInstance();
    void SetRenderTarget(EmDrawContext* context, unsigned int index, unsigned int handle) const;
};

}  // namespace Eva
}  // namespace XG
