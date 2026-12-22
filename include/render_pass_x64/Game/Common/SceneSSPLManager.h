#pragma once
// XG::Game::Common::SceneSSPLManager: screen space point lighting. A pool of
// point light sources; each frame the update task picks the used ones as
// candidates, and the render tasks light the screen with up to
// SSPL_SOURCE_RENDER_NUM_MAX of them, either full screen or into a low
// resolution canvas that a later task blends in.
#include <bitset>
#include <unordered_map>
#include <vector>
#include "XG/Api.h"
#include "XG/Monitor.h"
#include "XG/Singleton.h"
#include "Eva/EmMath.h"
#include "RenderPass/RenderPass.h"

namespace XG {
namespace Eva {
class EmDrawContext;
class EmTask;
}  // namespace Eva
namespace Game {
namespace Common {

// One point light. GUESS: field names; the uses are from the code.
struct SSPLSource {
    SSPLSource()
        : enable(0), constant_attenuation(1.0f), quadratic_attenuation(1.0f), range_start(0.0f), range_end(0.0f),
          position(0.0f, 0.0f, 0.0f, 1.0f) {
        color.Set(0.0f, 0.0f, 0.0f, 0.0f);  // GUESS: retail's colour starts cleared
        color.Set(0.0f, 0.0f, 0.0f, 1.0f);
    }
    void Reset();  // GUESS: name; back to the defaults

    int enable;                   // 0x00 skipped when drawing unless set
    float constant_attenuation;   // 0x04 attenuation mode 3
    float quadratic_attenuation;  // 0x08 attenuation mode 3
    float range_start;            // 0x0c
    float range_end;              // 0x10
    Eva::EmVector position;       // 0x20 world space
    Eva::EmColor color;           // 0x30 a scales the colour
};

// GUESS: field names. The canvases are RenderPass canvas handles.
struct SSPLRenderPassDesc {
    // MakePostTaskStates shows that the type has a constructor of its own (its
    // local shares a stack slot with the other descs). What it sets is not
    // known: the caller overwrites every member and no store is left.
    SSPLRenderPassDesc() {}
    int update_arg;                   // 0x00
    int render_arg;                   // 0x04
    int priority;                     // 0x08
    unsigned int blend_color;         // 0x0c
    unsigned int blend_depth;         // 0x10
    unsigned int depth_texture;       // 0x14
    unsigned int low_rez_color;       // 0x18
    unsigned int low_rez_texture;     // 0x1c
    unsigned int low_rez_depth;       // 0x20
    int extension;                    // 0x24
};

// Only a virtual destructor; keeps SceneSSPLManager's members at fixed offsets. GUESS.
class SceneSSPLManagerLayoutFixer {
public:
    virtual ~SceneSSPLManagerLayoutFixer() {}
};

class RENDERPASS_API SceneSSPLManager : public Singleton<SceneSSPLManager>, public SceneSSPLManagerLayoutFixer {
public:
    static const int SSPLS_ID_NONE = -1;
    static const int SSPLS_ID_NUM = 128;
    static const int SSPL_SOURCE_RENDER_NUM_MAX = 15;

    // GUESS: value names. How a source's light falls off (see getShaderConstantsAttn).
    enum SSPLSourceAttenuationMode {
        SSPLSourceAttenuationMode_Range = 0,
        SSPLSourceAttenuationMode_Linear = 1,
        SSPLSourceAttenuationMode_Instanced = 2,
        SSPLSourceAttenuationMode_Physical = 3,
    };
    enum SSPLSourceCullingMode { };

    SceneSSPLManager();
    virtual ~SceneSSPLManager();

    void Initialize();
    void Finalize();
    int IsInitialized() const;  // inline in SceneSSPLManager.cpp, called elsewhere
    void MakeSSPLRenderPassTaskState(const SSPLRenderPassDesc& desc);

    int CreateAddLightSource();
    void RemoveLightSource(int id);
    void RemoveAllLightSource();
    SSPLSource* GetLightSource(int id);

    void ChangeAttenuationMode(SSPLSourceAttenuationMode mode);
    SSPLSourceAttenuationMode GetAttenuationMode() const;
    void ChangeCullingMode(SSPLSourceCullingMode mode);
    SSPLSourceCullingMode GetCullingMode() const;

protected:
    // A used source and how far its light reaches, squared.
    struct Candidate {
        Candidate(int id_, float square_radius_) : id(id_), square_radius(square_radius_) {}
        int id;
        float square_radius;
    };

    static void updateScreenSpacePointLighting(Eva::EmTask& task);
    static void renderScreenSpacePointLightingLowRez(Eva::EmTask& task);
    static void renderScreenSpacePointLightingFull(Eva::EmTask& task) {
        SceneSSPLManager* manager = GetInstancePtr();
        if (manager && manager->m_render_pass_mode == 0) renderScreenSpacePointLightingDirect(task);
    }
    static void renderBlendLowRezSSPL(Eva::EmTask& task) {
        SceneSSPLManager* manager = GetInstancePtr();
        if (manager && manager->m_render_pass_mode == 1 && !manager->m_skip_low_rez_blend) {
            RenderPass::TaskProcBlendLowRez(task);
        }
    }
    static int renderScreenSpacePointLightingDirect(Eva::EmTask& task);

    void update(const Eva::EmDrawContext* context);
    void updateRenderPassMode() { m_render_pass_mode = 1; }
    void enableSkipLowRezBlend(int enable) { m_skip_low_rez_blend = enable; }

    void setupCandidatesManagement();
    void shutdownCandidatesManagement();
    void chooseCandidates(const Eva::EmDrawContext* context);
    void clearCandidates() { m_candidates.clear(); }
    int hasAnyCandidates() const { return m_candidates.size() > 0; }
    unsigned int getRenderingLightSourceNum() const;
    int needsRendering() const;

    float getLightSourceSquareRadius(const SSPLSource& source, SSPLSourceAttenuationMode mode) const {
        float square_radius = 0.0f;
        switch (mode) {
        case SSPLSourceAttenuationMode_Range:
        case SSPLSourceAttenuationMode_Linear:
        case SSPLSourceAttenuationMode_Instanced:
            square_radius = source.range_end * source.range_end;
            break;
        case SSPLSourceAttenuationMode_Physical: {
            float brightest = source.color.b;
            if (brightest < source.color.g) brightest = source.color.g;
            if (brightest < source.color.r) brightest = source.color.r;
            square_radius = (brightest * source.color.a * 512.0f - source.constant_attenuation) /
                            source.quadratic_attenuation;
            break;
        }
        }
        return square_radius;
    }
    void getShaderConstantsAttn(float& attn0, float& attn1, const SSPLSource& source,
                                SSPLSourceAttenuationMode mode) const {
        switch (mode) {
        case SSPLSourceAttenuationMode_Range:
            attn0 = source.range_start;
            attn1 = source.range_end;
            break;
        case SSPLSourceAttenuationMode_Linear:
        case SSPLSourceAttenuationMode_Instanced:
            attn0 = 1.0f / (source.range_end - source.range_start);
            attn1 = source.range_end;
            break;
        case SSPLSourceAttenuationMode_Physical:
            attn0 = source.constant_attenuation;
            attn1 = source.quadratic_attenuation;
            break;
        default:
            attn0 = 1.0f;
            attn1 = 1.0f;
            break;
        }
    }
    void setSSPLShaderConstants(Eva::EmDrawContext* context, int set_vertex_constants);

    void createResources();
    void releaseResources();

    mutable Monitor m_monitor;                                 // 0x10
    int m_initialized;                                         // 0x38
    unsigned int m_vertex_buffer;                              // 0x3c a unit cube
    unsigned int m_index_buffer;                               // 0x40
    SSPLSourceCullingMode m_culling_mode;                      // 0x44
    SSPLSourceAttenuationMode m_attenuation_mode;              // 0x48
    SSPLSource m_sources[SSPLS_ID_NUM];                        // 0x50
    std::bitset<SSPLS_ID_NUM> m_used;                          // 0x2050
    std::unordered_map<int, SSPLSource*> m_id_map;             // 0x2060
    std::vector<Candidate> m_candidates;                       // 0x20a0
    int m_render_pass_mode;                                    // 0x20b8 0 full screen, 1 low resolution
    int m_skip_low_rez_blend;                                  // 0x20bc
    unsigned int m_sampler;                                    // 0x20c0

private:
    friend void removeLightSource(SceneSSPLManager& manager, const int& id);
    SceneSSPLManager(const SceneSSPLManager&);
    SceneSSPLManager& operator=(const SceneSSPLManager&);
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
