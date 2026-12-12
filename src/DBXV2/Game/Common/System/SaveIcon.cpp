#include "XG/Heap.h"
#include "Game/Common/System/SaveIcon.h"
#include "Job/Functor.h"
#include "Game/Menu/OggyBase.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Eva/EmDrawContext.h"
#include "XG/OggyManager.h"
#ifdef interface
#undef interface
#endif

namespace XG { namespace ao {
void CProc<Game::Common::System::SaveIcon>::Proc(int) {
    if (m_func) (static_cast<Game::Common::System::SaveIcon*>(this)->*m_func)();
}
}}
namespace XG { namespace Game { namespace Common { namespace System {
namespace {
// Only observed provider slots are typed; no substitute middleware class.
template <class R, std::size_t Slot, class... A>
inline R invoke(void* object, A... args) {
    typedef R (__fastcall* Function)(void*, A...);
    return reinterpret_cast<Function>((*static_cast<void***>(object))[Slot])(object, args...);
}
template <std::size_t N>
inline bool sameEvent(const char* name, const char (&literal)[N]) {
    for (std::size_t i = 0; i < N; ++i) if (name[i] != literal[i]) return false;
    return true;
}
}
SaveIcon* SaveIcon::s_instance = nullptr;
inline SaveIcon::SaveIcon() : m_movie(nullptr), m_textures(nullptr), m_view(nullptr) { Release(); }
inline SaveIcon::~SaveIcon() { Release(); }
void SaveIcon::Create() {
    if (s_instance != nullptr) { delete s_instance; s_instance = nullptr; }
    s_instance = XG_NEW SaveIcon();
}
void SaveIcon::Destroy() {
    if (s_instance != nullptr) { delete s_instance; s_instance = nullptr; }
}
SaveIcon* SaveIcon::GetInstance() { return s_instance; }
void SaveIcon::OnUiEvent(const SaveIconEventName* event, OggyUiPrefix* view, SaveIcon* self) {
    if (view != self->m_view) return;
    if (sameEvent(event->name, "Opened")) self->m_opened = 1;
    else if (sameEvent(event->name, "Ended")) self->m_closed = 1;
}
inline void SaveIcon::ChangeState(ProcFunc state, int opened, int closed) {
    m_func = state;
    m_opened = opened;
    m_closed = closed;
    ResetCount();
    ResetTime();
}
void SaveIcon::Initialize() { Release(); SetProc(&SaveIcon::StateLoad); }
int SaveIcon::HasView() const { return m_view != nullptr; }
int SaveIcon::IsClosed() const { return m_closed; }
int SaveIcon::IsOpened() const { return m_view == nullptr || m_opened != 0; }
void SaveIcon::SubmitDraw() {
    if (m_view != nullptr && m_closed == 0 && IsLastFrameworkFrame()) {
        Job::QueuePrefix* queue = reinterpret_cast<Job::QueuePrefix*>(
            JobManager::GetInstancePtr()->GetSection(0x17));
        RegisterJobImpl(queue, this, &SaveIcon::RenderJob, nullptr);
    }
}
void SaveIcon::Open() {
    ProcFunc next = nullptr;
    int closed = 1;
    if (m_view != nullptr) {
        m_view->interface->set_member(m_view, m_open_start, nullptr, 0, nullptr);
        next = &SaveIcon::StateWaitOpened;
        closed = 0;
    }
    ChangeState(next, 0, closed);
}
void SaveIcon::Close() {
    ProcFunc next = nullptr;
    int opened = 0, closed = 1;
    if (m_view != nullptr) {
        m_view->interface->set_member(m_view, m_close_start, nullptr, 0, nullptr);
        next = &SaveIcon::StateWaitClosed;
        opened = 1;
        closed = 0;
    }
    ChangeState(next, opened, closed);
}
void SaveIcon::StateLoad() {
    if (GetCount() == 0) {
        m_movie = RequestFile("data/ui/iggy/SAVE.iggy", 0, 0x80);
        m_textures = RequestFile("data/ui/iggy/SAVE.iggytex", 0, 0x80);
    }
    if (!m_movie->IsLoaded() || !m_textures->IsLoaded()) return;
    OggyManager* manager = sub_140790710();
    unsigned int texture_size = invoke<unsigned int, 7>(m_textures);
    const void* textures = m_textures->GetData();
    unsigned int movie_size = invoke<unsigned int, 7>(m_movie);
    const void* movie = m_movie->GetData();
    m_view = invoke<OggyUiPrefix*, 21>(manager, movie, movie_size, textures, texture_size);
    m_open_start = m_view->interface->lookup(m_view, "OpenStart");
    m_close_start = m_view->interface->lookup(m_view, "CloseStart");
    // This callback's three-argument event/view/context ABI is separately
    // observed; the common prefix's one-argument callback view is insufficient.
    invoke<void, 35>(m_view, &SaveIcon::OnUiEvent, this);
    if (m_textures != nullptr) { ReleaseFile(m_textures); m_textures = nullptr; }
    if (m_movie != nullptr) { ReleaseFile(m_movie); m_movie = nullptr; }
    ChangeState(nullptr, 0, 1);
}
void SaveIcon::StateWaitClosed() {
    m_view->Display();
    if (m_closed != 0) SetProc(nullptr);
}
void SaveIcon::StateWaitOpened() {
    m_view->Display();
    if (m_opened != 0) SetProc(&SaveIcon::StateIdle);
}
void SaveIcon::StateIdle() { m_view->Display(); }
void SaveIcon::Release() {
    if (m_view != nullptr) {
        OggyManager* manager = sub_140790710();
        invoke<void, 25>(manager, m_view);
        m_view = nullptr;
    }
    m_open_start = 0;
    m_close_start = 0;
    if (m_textures != nullptr) { ReleaseFile(m_textures); m_textures = nullptr; }
    if (m_movie != nullptr) { ReleaseFile(m_movie); m_movie = nullptr; }
    ChangeState(nullptr, 0, 1);
}
void SaveIcon::RenderJob(Job::HandlePrefix* job) {
    if (m_view == nullptr || m_closed != 0) return;
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    Eva::EmDrawContext* context = draw->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device_context = context->GetGeDeviceContext();
    device_context->PushPriority();
    device_context->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device_context->SetPrioritySubScene(0x2b);
    device_context->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0xd));
    device_context->SetPriorityUser(0xfffff);
    device_context->ApplyPriority();
    OggyManager* manager = sub_140790710();
    void** table = *reinterpret_cast<void***>(manager);
    typedef void (__fastcall* DeviceCall)(OggyManager*, GE::DeviceWin32Dx11*);
    GE::DeviceWin32Dx11* device = context->GetGeDevice();
    reinterpret_cast<DeviceCall>(table[36])(manager, device);
    m_view->Draw(context);
    manager = sub_140790710();
    table = *reinterpret_cast<void***>(manager);
    device = context->GetGeDevice();
    reinterpret_cast<DeviceCall>(table[37])(manager, device);
    device_context->PopPriority();
    job->Detach();
    m_jobs.remove(job);
}
}}}}
static_assert(sizeof(XG::Job::Functor<XG::Game::Common::System::SaveIcon>) == 0x28, "observed job functor");
