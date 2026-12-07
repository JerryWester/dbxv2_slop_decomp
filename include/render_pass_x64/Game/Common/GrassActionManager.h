#pragma once
// XG::Game::Common::GrassActionManager: the "grass action map", a top-down
// render target around the stage centre into which characters stamp radial
// pushes; the grass shaders read it (together with a wind noise texture) to
// bend the grass. Scene holds one by value.
#include "XG/Api.h"
#include "Eva/EmMath.h"
#include "Game/Common/GrassActionResource.h"

namespace XG {
namespace Eva {
class EmCamera;
class EmDrawContext;
class EmGeDeviceContext;
}  // namespace Eva
namespace Game {
namespace Common {

class RENDERPASS_API GrassActionManager {
public:
    static const int CHARA_NUM = 10;
    static const int RADIAL_DIVISION = 12;

    // GUESS: every field name below; the offsets and uses are from the code.
    struct WindParam {
        WindParam() : speed(0.01f), wave_length(1.0f), dir_x(1.0f), dir_z(0.0f) {}
        float speed;        // 0x00 scales the scroll of the wind noise
        float wave_length;  // 0x04 sent to the shader as its reciprocal
        float dir_x;        // 0x08
        float dir_z;        // 0x0c
    };

    struct GrassParam {
        GrassParam() : fade_alpha(0x30) {}
        unsigned char fade_alpha;  // alpha of the rectangle that fades the map back each frame
    };

    struct GrassActionRadialParam {
        GrassActionRadialParam() : scale(1.0f), uv_scale(1.0f) {}
        float scale;     // 0x00 radius of a character's stamp
        float uv_scale;  // 0x04 strength of the push at the stamp's centre
    };

    struct PerformanceParam {
        PerformanceParam() : use_combined_map(0), disable(0), unk08(0.0f), unk0c(0.0f) {}
        int use_combined_map;  // 0x00 draw the precomputed map instead of the characters
        int disable;           // 0x04 skip the action map completely
        float unk08;
        float unk0c;
    };

    struct GrassActionCharaParam {
        GrassActionCharaParam() {
            pos.x = 0.0f;
            pos.y = 0.0f;
            pos.z = 0.0f;
            pos.w = 0.0f;
            power = 0.0f;
            unk14 = 0.0f;
        }
        Eva::EmVector pos;  // 0x00
        float power;        // 0x10 no stamp unless positive
        float unk14;
    };

    GrassActionManager();
    ~GrassActionManager();

    void Initialize();
    void Finalize();
    int IsInitCompleted() const { return m_resource ? m_resource->m_container != nullptr : 0; }
    int SetResource(const void** resources, unsigned int num);
    void ReleaseResource();
    void Update();

    void PreRenderMain(Eva::EmDrawContext* context);
    void PreRenderShadowGrass(Eva::EmDrawContext* context);
    void RenderGrassActionMap(Eva::EmDrawContext* context);
    void SetStageWindNoiseTexture(Eva::EmDrawContext* context, unsigned int slot);
    void UpdateMapProjectionMatrix(const Eva::EmCamera* camera);

    void SetGrassActionEnable(int enable) { m_enable = enable; }
    int IsGrassActionEnable() const { return m_enable; }
    void SetActionMapAreaCenter(const Eva::EmVector& center);
    void SetActionMapAreaWidth(const Eva::EmVector& width);
    void GetActionMapMatrix(Eva::EmMatrix& m) const;
    void GetViewMatrix(Eva::EmMatrix& m) const;
    void GetProjectionMatrix(Eva::EmMatrix& m) const;
    void SetGrassActionCharaParam(const GrassActionCharaParam& param, const unsigned int& index);
    void SetWindParam(const WindParam& param) { m_wind = param; }
    const WindParam& GetWindParam() const { return m_wind; }
    void SetGrassParam(const GrassParam& param) { m_grass = param; }
    const GrassParam& GetGrassParam() const { return m_grass; }
    void SetActionRadialParam(const GrassActionRadialParam& param) { m_radial = param; }
    const GrassActionRadialParam& GetActionRadialParam() const { return m_radial; }
    void SetPerformanceParam(const PerformanceParam& param) { m_performance = param; }
    const PerformanceParam& GetPerformanceParam() const { return m_performance; }

private:
    // One vertex of the radial stamp (position, uv).
    struct RadialVertex {
        float x, y, z;
        float u, v;
    };

    void createRadialBuffer();
    void createSampler();
    void destroySampler();
    void drawCombinedGrassActionMap(Eva::EmDrawContext* context);
    void drawGrassActionChara(Eva::EmDrawContext* context);
    void fadeGrassActionForce(Eva::EmDrawContext* context);
    void setShaderConstantActionAreaParam(Eva::EmGeDeviceContext* device);
    void setShaderConstantGrassAndWindParam(Eva::EmGeDeviceContext* device);
    void setShaderConstantPerformanceParam(Eva::EmGeDeviceContext* device);
    void updateWindParameter();

    int m_enable;                                            // 0x000
    Eva::EmMatrix m_action_map;                              // 0x010 view * projection
    Eva::EmMatrix m_view;                                    // 0x050
    Eva::EmMatrix m_projection;                              // 0x090
    Eva::EmVector m_center;                                  // 0x0d0
    Eva::EmVector m_width;                                   // 0x0e0
    Eva::EmVector m_origin;                                  // 0x0f0 centre - width / 2
    WindParam m_wind;                                        // 0x100
    GrassParam m_grass;                                      // 0x110
    GrassActionRadialParam m_radial;                         // 0x114
    PerformanceParam m_performance;                          // 0x11c
    float m_wind_offset[2];                                  // 0x12c scroll of the wind noise
    GrassActionResource* m_resource;                         // 0x138
    GrassActionCharaParam m_chara[CHARA_NUM];                // 0x140
    RadialVertex m_radial_vertices[RADIAL_DIVISION * 3];     // 0x280 a triangle fan as a list
    float m_height;                                          // 0x550 of the camera above the centre
    unsigned int m_sampler_noise;                            // 0x554
    unsigned int m_sampler_map;                              // 0x558
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
