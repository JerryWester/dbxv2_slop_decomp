#include "Afx/AppEvent.h"
#include "Afx/IFramework.h"
#include "Afx/ProfileKey.h"
#include "Eva/EmCanvasImpl.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmFileImpl.h"
#include "Eva/EmIndexBuffer.h"
#include "Eva/EmMaterialContainerList.h"
#include "Eva/EmSpriteWork.h"
#include "Eva/EmVertexBuffer.h"
#include "Eva/IEmMovie.h"
#include "Eva/IEmTraceEngine.h"
#include "GE/Device.h"

#include <limits.h>

namespace XG {
namespace Afx {

// The listeners that LoadEvaCoreModule, LoadEvaMovieModule, LoadEvaSpriteModule
// and LoadEvaVfxModule add to the application event. They have no RTTI.
// GUESS: the class names.

// Table 0x180353038. OnInitProfile (0x1800bc2f0), OnInitialize (0x1800bc580)
// and OnFinalize (0x1800bca70) are not written yet.
class EvaCoreEvent : public IEvent {
public:
    virtual void OnUpdate(Mode mode);
    virtual void OnPostUpdate();
    virtual void OnSync();
    virtual void OnLostDevice();
    virtual ErrorCode OnResetDevice();
};

// Table 0x1803533e8.
class EvaMovieEvent : public IEvent {
public:
    virtual ErrorCode OnInitialize();
    virtual void OnSync();
    virtual void OnFinalize();
};

// Table 0x180353520.
class EvaSpriteEvent : public IEvent {
public:
    virtual ErrorCode OnInitProfile(Profile& profile);
    virtual ErrorCode OnInitialize();
    virtual void OnFinalize();
};

// Table 0x180353640.
class EvaVfxEvent : public IEvent {
public:
    virtual ErrorCode OnInitProfile(Profile& profile);
    virtual ErrorCode OnInitialize();
    virtual void OnFinalize();
};

namespace {

inline void createSizeKey(Profile& profile, const char* name, unsigned int size) {
    profile.GetImpl()->CreateIntKey(name, 0, LLONG_MAX).SetInt(size);
}

inline unsigned int getSize(Profile* profile, const char* name) {
    return static_cast<unsigned int>(profile->GetImpl()->FindKey(name).GetInt());
}

// EmDraw::SetFullScreenSize, inlined.
inline void setFullScreenSize(Eva::EmDraw* draw, unsigned int width, unsigned int height) {
    draw->m_width = width > 640 ? width : 640;
    draw->m_height = height > 360 ? height : 360;
}

}  // namespace

// Core ---------------------------------------------------------------------------

void EvaCoreEvent::OnUpdate(Mode mode) {
    (void)mode;
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    GE::ICommandQueue* queue = GE::Engine::GetInstance()->vf06();
    for (unsigned int i = 0; i < draw->contextArray()->m_count; ++i) {
        Eva::EmDrawContextArray* contexts = draw->contextArray();
        Eva::EmDrawContext* context = i < contexts->m_count ? &contexts->m_data[i] : contexts->m_data;
        queue->vf02(reinterpret_cast<GE::CmdUnit*>(context->m_ge_device_context.m_cmd_unit), 0);
    }
}

// Counts the containers that were added during the frame.
void EvaCoreEvent::OnPostUpdate() {
    Eva::EmMaterialContainerList::Internal* list = Eva::EmMaterialContainerList::m_pInstance->m_internal;
    list->m_count += list->m_pending;
    list->m_pending = 0;
}

void EvaCoreEvent::OnSync() {
    Eva::EmDraw::GetInstance()->contextArray()->m_data->m_ge_device_context.m_res_buffer.ReleaseDirectAll();
    Eva::EmFileSystemImpl::GetInstance()->Wake();
}

void EvaCoreEvent::OnLostDevice() {
    // EmDraw::LostDevice, inlined.
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    if (draw->m_lost_device_callback) draw->m_lost_device_callback();
    Eva::EmCanvasPortfolio::GetInstance()->LostDevice();
    Eva::EmVertexBufferMemoryPool::m_pInstance->LostDevice();
    Eva::EmIndexBufferMemoryPool::m_pInstance->LostDevice();
    draw->contextArray()->m_data->m_ge_device_context.m_res_buffer.ReleaseDirectAll();
    draw->m_lost_count++;
}

ErrorCode EvaCoreEvent::OnResetDevice() {
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    const ScreenInfo* screen = IFramework::GetInstance()->DoGetScreenInfo(0);
    setFullScreenSize(draw, screen->client_width, screen->client_height);
    draw->ResetDevice();
    return kErrorCode_Success;
}

// Movie --------------------------------------------------------------------------

ErrorCode EvaMovieEvent::OnInitialize() {
    Eva::IEmMovie::GetInstance()->Initialize();
    return kErrorCode_Success;
}

void EvaMovieEvent::OnSync() { Eva::IEmMovie::GetInstance()->Update(); }

void EvaMovieEvent::OnFinalize() { Eva::IEmMovie::GetInstance()->Finalize(); }

// Sprite -------------------------------------------------------------------------

ErrorCode EvaSpriteEvent::OnInitProfile(Profile& profile) {
    createSizeKey(profile, "Eva/Sprite/MaxActionSize", 1024);
    createSizeKey(profile, "Eva/Sprite/MaxNodeSize", 1024);
    createSizeKey(profile, "Eva/Sprite/MaxBlockSize", 256);
    createSizeKey(profile, "Eva/Sprite/MaxDrawSize", 256);
    createSizeKey(profile, "Eva/Sprite/MaxAccumSize", 32);
    createSizeKey(profile, "Eva/Sprite/MaxFuncSize", 256);
    return kErrorCode_Success;
}

ErrorCode EvaSpriteEvent::OnInitialize() {
    Profile* profile = IFramework::GetInstance()->DoGetProfile();
    Eva::EmSpriteSystemDesc desc;
    desc.action_count = getSize(profile, "Eva/Sprite/MaxActionSize");
    desc.node_count = getSize(profile, "Eva/Sprite/MaxNodeSize");
    desc.batch_entry_count = getSize(profile, "Eva/Sprite/MaxBlockSize");
    desc.draw_queue_count = getSize(profile, "Eva/Sprite/MaxDrawSize");
    desc.accum_count = getSize(profile, "Eva/Sprite/MaxAccumSize");
    desc.function_count = getSize(profile, "Eva/Sprite/MaxFuncSize");
    static_cast<Eva::IEmSpriteSystem*>(Eva::GetSpriteWork())->Initialize(&desc);
    return kErrorCode_Success;
}

void EvaSpriteEvent::OnFinalize() { static_cast<Eva::IEmSpriteSystem*>(Eva::GetSpriteWork())->Finalize(); }

// Trace --------------------------------------------------------------------------

ErrorCode EvaVfxEvent::OnInitProfile(Profile& profile) {
    createSizeKey(profile, "Eva/Vfx/Trace/MaxTCBSize", 32);
    createSizeKey(profile, "Eva/Vfx/Trace/MaxWorkSize", 128);
    createSizeKey(profile, "Eva/Vfx/Trace/MaxPointize", 2048);  // the name is spelled like this in the game
    createSizeKey(profile, "Eva/Vfx/Trace/MaxFieldSize", 4096);
    return kErrorCode_Success;
}

ErrorCode EvaVfxEvent::OnInitialize() {
    Profile* profile = IFramework::GetInstance()->DoGetProfile();
    Eva::EmTraceEngineDesc desc;
    desc.trace_max = getSize(profile, "Eva/Vfx/Trace/MaxTCBSize");
    desc.emitter_max = getSize(profile, "Eva/Vfx/Trace/MaxWorkSize");
    desc.node_max = getSize(profile, "Eva/Vfx/Trace/MaxPointize");
    desc.element_max = getSize(profile, "Eva/Vfx/Trace/MaxFieldSize");
    Eva::IEmTraceEngine::GetInstance()->Initialize(&desc);
    return kErrorCode_Success;
}

void EvaVfxEvent::OnFinalize() { Eva::IEmTraceEngine::GetInstance()->Finalize(); }

}  // namespace Afx
}  // namespace XG
