// XG::DynToon::DynToonLightInterface: pools of light sources and their
// pixel shader constants.
#include "DynToon/DynToonLightInterface.h"
#include "Eva/EmDrawContext.h"
#include "XG/Heap.h"
#include "XG/Math.h"

namespace XG {
namespace DynToon {

DynToonLightInterface::DynToonLightInterface() : m_initialized(0) {}

DynToonLightInterface::~DynToonLightInterface() {
    m_initialized = 0;
    shutdownLightSrcManagement();
}

void DynToonLightInterface::ApplyShaderConstants(Eva::EmDrawContext* context, const IDynToonLightSource* source,
                                                 const Eva::EmVector* position) {
    Eva::EmGeDeviceContext* gdc = context->GetGeDeviceContext();
    {
        Vector4 params[3];
        params[0].x = source->GetBaseAlpha();
        params[0].y = source->GetBlendAlpha();
        params[0].z = 0.0f;
        params[0].w = 0.0f;
        params[1].x = source->GetAttenuationStart();
        params[1].y = source->GetAttenuationEnd();
        params[1].z = 0.0f;
        params[1].w = 0.0f;
        Eva::EmVector pos;
        if (position) {
            pos = *position;
        } else {
            source->GetPosition(pos);
        }
        params[2].x = pos.x;
        params[2].y = pos.y;
        params[2].z = pos.z;
        params[2].w = 1.0f;
        gdc->SetPixelShaderConstantF(0x71, &params[0].x, 3);
    }
    {
        Vector4 params[3];
        Eva::EmColor diffuse;
        source->GetDiffuseColor(diffuse);
        params[0] = reinterpret_cast<const Vector4&>(diffuse);
        Eva::EmColor rim;
        source->GetRimColor(rim);
        params[1] = reinterpret_cast<const Vector4&>(rim);
        Eva::EmColor specular;
        source->GetSpecularColor(specular);
        params[2] = reinterpret_cast<const Vector4&>(specular);
        gdc->SetPixelShaderConstantF(0x5e, &params[0].x, 3);
    }
}

namespace {
// GUESS: a file-local helper; both Create* functions share its shape.
__forceinline IDynToonLightSource* acquireLightSrc(std::deque<IDynToonLightSource*>& free_list,
                                            std::set<IDynToonLightSource*>& used) {
    if (free_list.empty()) return nullptr;
    IDynToonLightSource* source = free_list.front();
    used.insert(source);
    free_list.pop_front();
    source->Clear();
    return source;
}
}  // namespace

DynToonLightSourceBasic* DynToonLightInterface::CreateLightSourceBasic() {
    return static_cast<DynToonLightSourceBasic*>(acquireLightSrc(m_free[kBasic], m_used[kBasic]));
}

DynToonLightSourceEmLight* DynToonLightInterface::CreateLightSourceEmLight(Eva::EmLight* light) {
    DynToonLightSourceEmLight* source =
        static_cast<DynToonLightSourceEmLight*>(acquireLightSrc(m_free[kEmLight], m_used[kEmLight]));
    source->setEmLight(light);
    return source;
}

void DynToonLightInterface::Finalize() {
    m_initialized = 0;
    shutdownLightSrcManagement();
}

void DynToonLightInterface::Initialize() {
    setupLightSrcManagement();
    m_initialized = 1;
}

void DynToonLightInterface::ReleaseLightSource(IDynToonLightSource* source) {
    if (!source) return;
    for (int type = 0; type < kNumImplType; ++type) {
        if (m_used[type].find(source) != m_used[type].end()) {
            m_free[type].push_back(source);
            m_used[type].erase(source);
            break;
        }
    }
    clearLightSrc(source);
}

void DynToonLightInterface::setupLightSrcManagement() {
    for (int type = 0; type < kNumImplType; ++type) {
        std::deque<IDynToonLightSource*>().swap(m_free[type]);
        m_used[type].clear();
        for (int i = 0; i < kPoolSize; ++i) {
            IDynToonLightSource* source = getLightSrcPoolElement(static_cast<LightSourceImplType>(type), i);
            clearLightSrc(source);
            m_free[type].push_back(source);
        }
    }
}

void DynToonLightInterface::shutdownLightSrcManagement() {
    for (int type = 0; type < kNumImplType; ++type) {
        std::deque<IDynToonLightSource*>().swap(m_free[type]);
        m_used[type].clear();
    }
}

}  // namespace DynToon
}  // namespace XG
