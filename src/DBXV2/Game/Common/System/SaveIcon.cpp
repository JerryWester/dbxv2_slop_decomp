#include "XG/Heap.h"
#include "Game/Common/System/SaveIcon.h"
#include "Job/Functor.h"
#include "Game/Menu/OggyBase.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Eva/EmDrawContext.h"
#include "XG/COggyPlayer.h"
#include "XG/OggyManager.h"
#include <cstring>
#ifdef interface
#undef interface
#endif

namespace XG { namespace ao {
void CProc<Game::Common::System::SaveIcon>::Proc(int) {
    if (m_func) (static_cast<Game::Common::System::SaveIcon*>(this)->*m_func)();
}
}}
namespace XG { namespace Game { namespace Common { namespace System {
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
void SaveIcon::OnUiEvent(const SaveIconEventName* event, OggyPlayer* view, SaveIcon* self) {
    if (view != self->m_view) return;
    if (std::strcmp(event->name, "Opened") == 0) self->m_opened = 1;
    else if (std::strcmp(event->name, "Ended") == 0) self->m_closed = 1;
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
        RegisterJobImpl(reinterpret_cast<Job::QueuePrefix*>(JobManager::GetInstancePtr()->GetSection(0x17)), this,
                        &SaveIcon::RenderJob, nullptr);
    }
}
void SaveIcon::Open() {
    if (m_view == nullptr) {
        ChangeState(nullptr, 0, 1);
        return;
    }
    m_view->InvokeMember(m_open_start, nullptr, 0, nullptr);
    ChangeState(&SaveIcon::StateWaitOpened, 0, 0);
}
void SaveIcon::Close() {
    if (m_view == nullptr) {
        ChangeState(nullptr, 0, 1);
        return;
    }
    m_view->InvokeMember(m_close_start, nullptr, 0, nullptr);
    ChangeState(&SaveIcon::StateWaitClosed, 1, 0);
}
void SaveIcon::StateLoad() {
    if (GetCount() == 0) {
        m_movie = RequestFile("data/ui/iggy/SAVE.iggy", 0, 0x80);
        m_textures = RequestFile("data/ui/iggy/SAVE.iggytex", 0, 0x80);
    }
    if (!m_movie->IsLoaded() || !m_textures->IsLoaded()) return;
    OggyManager* manager = sub_140790710();
    unsigned int texture_size = m_textures->GetSize();
    const void* textures = m_textures->GetData();
    unsigned int movie_size = m_movie->GetSize();
    const void* movie = m_movie->GetData();
    m_view = reinterpret_cast<OggyPlayer*>(manager->CreateMovie(movie, movie_size, textures, texture_size));
    m_open_start = m_view->Lookup("OpenStart");
    m_close_start = m_view->Lookup("CloseStart");
    m_view->SetEventCallback(reinterpret_cast<OggyEventCallback>(&SaveIcon::OnUiEvent), this);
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
        manager->ReleaseMovie(reinterpret_cast<OggyUiPrefix*>(m_view));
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
    sub_140790710()->BeginDraw(context->GetGeDevice());
    m_view->Draw(context);
    sub_140790710()->SetDevice(context->GetGeDevice());
    device_context->PopPriority();
    Job::HandlePrefix* handle = job;
    handle->Detach();
    m_jobs.remove(handle);
}
}}}}
static_assert(sizeof(XG::Job::Functor<XG::Game::Common::System::SaveIcon>) == 0x28, "observed job functor");
