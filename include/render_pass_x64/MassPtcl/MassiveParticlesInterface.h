#pragma once
// XG::MassPtcl::MassiveParticlesInterface: GPU particles. One client at a
// time drives a ParticleManager through a preset; compute shaders emit and
// move the particles and one indirect draw renders them.
// MassiveParticlesClient is the handle the game holds; it forwards to the
// interface singleton.
#include <intrin.h>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "XG/Api.h"
#include "XG/Math.h"
#include "XG/Monitor.h"
#include "XG/Singleton.h"
#include "MassPtcl/ParticleManager.h"
#include "MassPtcl/ParticlePreset.h"
#include "RenderPass/RenderPass.h"
#include "Game/Common/FileLoaderInterface.h"

namespace XG {
namespace Eva { class EmDrawContext; class EmTask; class EmTextureContainer; }
namespace MassPtcl {

class MassiveParticlesClient;


class RENDERPASS_API MassiveParticlesInterface : public Singleton<MassiveParticlesInterface> {
    friend class MassiveParticlesClient;

public:
    // GUESS: names. Above ACTIVITY_LOW the preset updates the emitters.
    enum ParticleActivityLevel {
        ACTIVITY_NONE = 0,
        ACTIVITY_LOW = 1,
        ACTIVITY_HIGH = 2,
    };

    typedef std::function<std::unique_ptr<Game::Common::FileLoaderInterface>(int)> FileLoaderFactory;
    typedef std::function<void(Eva::EmDrawContext*)> DrawCallback;

    static const unsigned int c_max_particle_num;

    MassiveParticlesInterface();
    virtual ~MassiveParticlesInterface();

    void Initialize();
    void Finalize();
    void SetFileLoader(const FileLoaderFactory& factory);

    unsigned __int64 CreateClient();
    void ReleaseClient(unsigned __int64 handle);
    void ReleaseAllClients() {
        MonitorLock lock(m_monitor);
        releaseAllClientHandles();
    }
#ifdef RENDERPASS_EXPORTS
    MassiveParticlesClient* GetClient(unsigned __int64 handle) {
        MonitorLock lock(m_monitor);
        if (handle == INVALID_HANDLE) return nullptr;
        if (handle != m_client_handle) return nullptr;
        return m_client.get();
    }
#else
    MassiveParticlesClient* GetClient(unsigned __int64 handle);
#endif

    unsigned __int64 GetPresetNum() const { return m_presets.size(); }
    const char* GetPresetName(unsigned int index) const {
        if (index >= m_presets.size()) return nullptr;
        return m_presets[index].second.c_str();
    }
    int IsPresetDisableOption(const char* name) const;

#ifdef RENDERPASS_EXPORTS
    void RequestUpdate() { _InterlockedIncrement(reinterpret_cast<volatile long*>(&m_update_request)); }
#else
    void RequestUpdate();
#endif
    void ClearUpdateRequest() { _InterlockedExchange(reinterpret_cast<volatile long*>(&m_update_request), 0); }
#ifdef RENDERPASS_EXPORTS
    void RequestSkipRender() { _InterlockedIncrement(reinterpret_cast<volatile long*>(&m_skip_render_request)); }
#else
    void RequestSkipRender();
#endif
    void ClearSkipRenderRequest() { _InterlockedExchange(reinterpret_cast<volatile long*>(&m_skip_render_request), 0); }

    void MakeMassiveParticleRenderPassTaskState(int update_arg, int render_arg,
                                                RenderPass::SubScenePriority update_priority,
                                                RenderPass::SubScenePriority render_priority,
                                                DrawCallback pre_render, DrawCallback post_render);

private:
    enum { INVALID_HANDLE = -1 };
    enum { PARTICLE_BUFFER_NUM = 2 };

    typedef std::pair<std::unique_ptr<ParticlePresetBase>, std::string> PresetEntry;
    typedef std::pair<int, std::string> ShaderEntry;
    // GUESS: which of the two lists holds the unsigned index. The element types
    // must differ: Finalize inlines clear() for each list, and v141 /Ob1 only
    // does that when a list type has a single clear() call.
    typedef std::pair<unsigned int, std::string> RenderEntry;

    ParticleManager* GetParticleManager() { return m_particle_manager.get(); }
    void ResetParticles() { m_reset_request = 1; }
    void SetActivity(ParticleActivityLevel level) { m_activity = level; }
    ParticleActivityLevel GetParticleActivity() const { return m_activity; }
    void SetPreset(int enable, unsigned int index);
    unsigned int GetPresetIndex() const { return m_preset_index; }
    int IsPresetEnabled() const { return m_preset_enabled == 1; }
    int IsPresetUpdateActive() const { return m_preset_enabled == 1 && m_activity > ACTIVITY_LOW; }
    int IsPresetEnd(unsigned int index) const {
        if (index >= m_presets.size()) return 1;
        return m_presets[index].first->IsEnd();
    }
    int IsPresetRepeat(unsigned int index) const {
        if (index >= m_presets.size()) return 0;
        return m_presets[index].first->IsRepeat();
    }
    void RestartPreset() { m_presets[m_preset_index].first->Restart(m_particle_manager.get()); }
    const PresetControlParam& GetPresetControlParam() { return m_presets[m_preset_index].first->GetControlParam(); }
    void SetPresetControlParam(const PresetControlParam& param) {
        m_presets[m_preset_index].first->SetControlParam(param);
    }
    void SetEmissionType(unsigned int index) { m_emission_type_index = index; }
    void SetEmissionType(const char* name);
    unsigned int GetEmissionTypeIndex() const { return m_emission_type_index; }
    const char* GetEmissionTypeName(unsigned int index) const {
        if (index >= m_emission_types.size()) return nullptr;
        return m_emission_types[index].second.c_str();
    }
    unsigned __int64 GetEmissionTypeNum() const { return m_emission_types.size(); }
    void SetRenderType(unsigned int index) { m_render_type_index = index; }
    void SetRenderType(const char* name);
    unsigned int GetRenderTypeIndex() const { return m_render_type_index; }
    const char* GetRenderTypeName(unsigned int index) const {
        if (index >= m_render_types.size()) return nullptr;
        return m_render_types[index].second.c_str();
    }
    unsigned __int64 GetRenderTypeNum() const { return m_render_types.size(); }

    unsigned __int64 allocClientHandle() {
        if (m_client_handle != INVALID_HANDLE) return INVALID_HANDLE;
        if (m_released_client_handle != INVALID_HANDLE) {
            m_client_handle = m_released_client_handle;
            m_released_client_handle = INVALID_HANDLE;
        } else {
            m_client_handle = 0x12345678;
        }
        return m_client_handle;
    }
    void releaseClientHandle(unsigned __int64 handle) {
        if (handle == m_client_handle) {
            // Bump the serial in the high half so the old handle misses.
            unsigned __int64 serial = (handle >> 32) + 1;
            m_released_client_handle = (serial << 32) | (handle & 0xffffffff);
            m_client_handle = INVALID_HANDLE;
        }
    }
    void releaseAllClientHandles() {
        m_released_client_handle = INVALID_HANDLE;
        m_client_handle = INVALID_HANDLE;
    }

    void update();
    void dispatchPtclUpdate();
    void preRender();
    void render();
    static void updateMassiveParticles(Eva::EmTask& task);
    static void renderMassiveParticles(Eva::EmTask& task);

    int m_initialized;                                  // 0x008
    int m_texture_ready;                                // 0x00c
    unsigned int m_vertex_buffer;                       // 0x010
    unsigned int m_index_buffer;                        // 0x014
    unsigned int m_dispatch_args;                       // 0x018 indirect args of the update shader
    unsigned int m_draw_args[2];                        // 0x01c indirect args of the draw
    unsigned int m_particle_buffers[PARTICLE_BUFFER_NUM];  // 0x024 ping-pong
    std::unique_ptr<Game::Common::FileLoaderInterface> m_file_loader;  // 0x030
    Eva::EmTextureContainer* m_texture;                 // 0x038
    unsigned int m_sampler;                             // 0x040
    int m_setup_shader;                                 // 0x044
    int m_update_shader;                                // 0x048
    unsigned int m_buffer_index;                        // 0x04c which particle buffer is current
    int m_has_particles;                                // 0x050
    int m_reset_request;                                // 0x054
    int m_reset;                                        // 0x058
    ParticleActivityLevel m_activity;                   // 0x05c
    int m_preset_enabled;                               // 0x060
    unsigned int m_preset_index;                        // 0x064
    unsigned int m_emission_type_index;                 // 0x068
    int m_unk6c;
    unsigned int m_render_type_index;                   // 0x070
    int m_unk74;
    __declspec(align(16)) Vector4 m_render_translation;                 // 0x080
    unsigned int m_update_request;                      // 0x090
    unsigned int m_skip_render_request;                 // 0x094
    DrawCallback m_pre_render;                          // 0x098
    DrawCallback m_post_render;                         // 0x0d8
    std::unique_ptr<ParticleManager> m_particle_manager;  // 0x118
    std::vector<PresetEntry> m_presets;                 // 0x120
    std::vector<ShaderEntry> m_emission_types;          // 0x138 compute shader per emitter shape
    std::vector<RenderEntry> m_render_types;            // 0x150 technique per particle look
    unsigned __int64 m_client_handle;                   // 0x168
    unsigned __int64 m_released_client_handle;          // 0x170
    std::unique_ptr<MassiveParticlesClient> m_client;   // 0x178
    Monitor m_monitor;                                  // 0x180
};

class RENDERPASS_API MassiveParticlesClient {
public:
    MassiveParticlesClient() {}
    ~MassiveParticlesClient() { Initialize(); }

    void Initialize();
    ParticleManager* GetParticleManager();
    void ResetParticles();
    void SetActivity(MassiveParticlesInterface::ParticleActivityLevel level);
    MassiveParticlesInterface::ParticleActivityLevel GetParticleActivity() const;
    void SetPreset(int enable, unsigned int index);
    unsigned int GetPresetIndex() const;
    int IsPresetEnabled() const;
    int IsPresetUpdateActive() const;
    int IsPresetEnd(unsigned int index) const;
    int IsPresetRepeat(unsigned int index) const;
    void RestartPreset();
    const PresetControlParam& GetPresetControlParam();
    void SetPresetControlParam(const PresetControlParam& param);
    void SetEmissionType(unsigned int index);
    void SetEmissionType(const char* name);
    unsigned int GetEmissionTypeIndex() const;
    const char* GetEmissionTypeName(unsigned int index) const;
    unsigned __int64 GetEmissionTypeNum() const;
    void SetRenderType(unsigned int index);
    void SetRenderType(const char* name);
    unsigned int GetRenderTypeIndex() const;
    const char* GetRenderTypeName(unsigned int index) const;
    unsigned __int64 GetRenderTypeNum() const;
    void SetRenderTranslation(const Vector4& translation);
    const Vector4& GetRenderTranslation() const;
};

inline void MassiveParticlesClient::Initialize() {
    if (MassiveParticlesInterface* p = MassiveParticlesInterface::GetInstancePtr()) {
        p->SetActivity(MassiveParticlesInterface::ACTIVITY_LOW);
    }
}

}  // namespace MassPtcl
}  // namespace XG
