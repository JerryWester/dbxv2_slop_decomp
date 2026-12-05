#pragma once
#include "XG/Api.h"
#include "Eva/EmCamera.h"

struct ID3D11Device;
struct ID3D11DeviceContext;

namespace XG {
namespace GE { class DeviceWin32Dx11; class CommandList; class CmdUnit; }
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
    void ResetContextStateCommand();

    unsigned char m_unk000[0xd8];
    unsigned int m_priority[4];  // 0xd8  saved/restored by EmMaterial
    unsigned char m_unk0e8[0x3f8 - 0xe8];
};

class XGCORE_API EmShaderContext {
public:
    void ResetContext(unsigned int a, unsigned int b);

    unsigned char m_data[0x800];
};

class XGCORE_API EmDrawContext {
public:
    // Flags in m_flags.
    enum {
        FLAG_TEXTURE = 0x1,
        FLAG_MATERIAL = 0x2,
        FLAG_BLEND_SORT = 0x4,
        FLAG_FRUSTUM_CULLING = 0x8,
        FLAG_BLEND_ONLY_SUB_SCENE = 0x10,
        FLAG_PREV_PALETTE_MATRIX = 0x20,
        FLAG_STENCIL_OBJECT_MODE = 0x40,
        FLAG_SUB_SCENE_CHANGE = 0x80,
        FLAG_ACAA_MODE = 0x100,
        FLAG_SHADOW_MAP_TEXTURE = 0x200,
    };

    EmShaderContext* GetShaderContext();
    const EmShaderContext* GetShaderContext() const;
    EmGeDeviceContext* GetGeDeviceContext();
    const EmGeDeviceContext* GetGeDeviceContext() const;
    EmGeDeviceContext* GetGDC();
    const GE::DeviceWin32Dx11* GetGeDevice() const;
    const GE::CmdUnit* GetCommandUnit() const;
    unsigned int GetContextId() const;
    void SetD3DDevice(ID3D11Device* device, ID3D11DeviceContext* device_context);
    void ResetContext(unsigned int a, unsigned int b);

    void SetCommonMaterial(int index);
    int GetCommonMaterialIndex();
    void ApplyCommonMaterial(unsigned int flags);

    EmTextureContainer* GetTextureContainer();
    void SetTextureContainer(EmTextureContainer* container);
    EmMaterialContainer* GetMaterialContainer();
    void SetMaterialContainer(EmMaterialContainer* container);
    unsigned int GetMaterialAnimationChannelFlag() const;
    void SetMaterialAnimationChannelFlag(unsigned int flag);

    unsigned int GetDrawContextFlag() const;
    void SetDrawContextFlag(unsigned int flag);
    void SetDrawContextFlagOn(unsigned int flag);
    void SetDrawContextFlagOff(unsigned int flag);
    int IsDrawContextFlag(unsigned int flag) const;

    int GetTextureEnable() const;
    void SetTextureEnable(int enable);
    int GetMaterialEnable() const;
    void SetMaterialEnable(int enable);
    int GetBlendSortEnable() const;
    void SetBlendSortEnable(int enable);
    int GetFrustumCullingEnable(EmFrustum* frustum, EmMatrix* matrix) const;
    void SetFrustumCullingEnable(int enable, const EmFrustum* frustum, const EmMatrix* matrix);
    int GetBlendOnlySubSceneEnable() const;
    void SetBlendOnlySubSceneEnable(int enable);
    int GetPrevPaletteMatrixEnable() const;
    void SetPrevPaletteMatrixEnable(int enable);
    int GetStencilObjectModeEnable() const;
    void SetStencilObjectModeEnable(int enable);
    int GetSubSceneChangeEnable() const;
    void SetSubSceneChangeEnable(int enable);
    int GetAcaaModeEnable() const;
    void SetAcaaModeEnable(int enable);
    int GetShadowMapTextureEnable() const;
    void SetShadowMapTextureEnable(int enable, unsigned int slot, unsigned int canvas);

    ID3D11Device* m_device;                       // 0x000
    ID3D11DeviceContext* m_device_context;        // 0x008
    EmShaderContext m_shader_context;             // 0x010
    EmGeDeviceContext m_ge_device_context;        // 0x810
    unsigned char m_cmd_unit[0x10];               // 0xc08  GE::CmdUnit
    unsigned char m_ge_device[0x10];              // 0xc18  GE::DeviceWin32Dx11
    GE::CommandList* m_command_list;              // 0xc28
    unsigned int m_flags;                         // 0xc30
    EmTextureContainer* m_texture_container;      // 0xc38
    EmMaterialContainer* m_material_container;    // 0xc40
    unsigned int m_shadow_map_canvas;             // 0xc48
    unsigned int m_shadow_map_slot;               // 0xc4c
    EmFrustum m_culling_frustum;                  // 0xc50
    EmMatrix m_culling_matrix;                    // 0xc80
    int m_common_material_index;                  // 0xcc0
    unsigned int m_material_animation_channel;    // 0xcc4
    unsigned char m_unkcc8[8];
    unsigned int m_context_id;                    // 0xcd0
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
