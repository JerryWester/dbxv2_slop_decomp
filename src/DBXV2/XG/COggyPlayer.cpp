#include "XG/COggyPlayer.h"
#include <cstring>
#include "Afx/IFramework.h"
#include "XG/Heap.h"

// Movie library entry points this wrapper calls. GUESS: parameter names.
struct IggyProperties {
    int movie_width;
    int movie_height;
    float unknown08;
    float movie_frame_rate;
};

extern "C" {
__declspec(dllimport) Iggy* IggyPlayerCreateFromMemory(const void* data, unsigned int size, const void* config);
__declspec(dllimport) void IggyPlayerSetUserdata(Iggy* player, void* userdata);
__declspec(dllimport) void IggyPlayerInitializeAndTickRS(Iggy* player);
__declspec(dllimport) void IggyPlayerPlay(Iggy* player);
__declspec(dllimport) void* IggyPlayerGetGeneric(Iggy* player);
__declspec(dllimport) void IggyPlayerDestroy(Iggy* player);
__declspec(dllimport) void IggyPlayerSetDisplaySize(Iggy* player, int width, int height);
__declspec(dllimport) void IggyPlayerSetStageSize(Iggy* player, int width, int height);
__declspec(dllimport) IggyProperties* IggyPlayerProperties(Iggy* player);
__declspec(dllimport) void IggyPlayerSetRootTransform(Iggy* player, const float* matrix, float x, float y);
__declspec(dllimport) void IggyPlayerSetAntialiasing(Iggy* player, int mode);
__declspec(dllimport) void IggyPlayerEnableMouseProcessing(Iggy* player, int enable);
__declspec(dllimport) void IggyPlayerConfigureGCBehavior(Iggy* player, void (*callback)(Iggy*, void*), int mode);
__declspec(dllimport) void IggyPlayerFlushAll(Iggy* player);
__declspec(dllimport) void IggyPlayerGarbageCollect(Iggy* player, int percent);
__declspec(dllimport) std::uintptr_t IggyPlayerCreateFastNameUTF8(Iggy* player, const char* name, int length);
__declspec(dllimport) int IggyPlayerCallFunctionRS(Iggy* player, void* result, std::uintptr_t member, int count,
                                                   const void* arguments);
__declspec(dllimport) void IggyPlayerSetBitmapFontCaching(Iggy* player, int first, int second, int third,
                                                          int fourth);
__declspec(dllimport) void IggyPlayerTickRS(Iggy* player);
}

namespace XG {

namespace {
void OnGarbageCollect(Iggy*, void*) {}
}  // namespace

__forceinline void COggyPlayer::Reset() {
    m_text_translate = -1;
    m_texture_set = -1;
    m_movie_width = 0;
    m_movie_height = 0;
    Afx::IFramework* framework = Afx::IFramework::GetInstance();
    m_stage_width = framework->GetViewportWidth();
    m_stage_height = framework->GetViewportHeight();
    m_x = 0.0f;
    m_y = 0.0f;
    m_transform[0] = 1.0f;
    m_transform[1] = 0.0f;
    m_transform[2] = 0.0f;
    m_transform[3] = 1.0f;
    m_pending_ticks = 0.0f;
    m_listeners[0] = nullptr;
    m_listeners[1] = nullptr;
    m_listeners_enabled = 0;
    m_event_callback = nullptr;
    m_event_context = nullptr;
}

__forceinline void COggyPlayer::Open(const void* movie, unsigned int movie_size) {
    m_player = IggyPlayerCreateFromMemory(movie, movie_size, m_manager->GetPlayerConfig());
    if (m_player) {
        IggyPlayerSetUserdata(m_player, nullptr);
        IggyPlayerInitializeAndTickRS(m_player);
        IggyPlayerPlay(m_player);
    }
}

__forceinline void COggyPlayer::SetUp() {
    if (m_player) {
        Afx::IFramework* framework = Afx::IFramework::GetInstance();
        IggyPlayerSetDisplaySize(m_player, framework->GetViewportWidth(), framework->GetViewportHeight());
        const IggyProperties* properties = IggyPlayerProperties(m_player);
        m_movie_width = properties->movie_width;
        m_movie_height = properties->movie_height;
        m_stage_width = m_movie_width;
        m_stage_height = m_movie_height;
        IggyPlayerSetStageSize(m_player, m_stage_width, m_stage_height);
        IggyPlayerSetRootTransform(m_player, m_transform, m_x, m_y);
        IggyPlayerSetAntialiasing(m_player, 8);
        IggyPlayerEnableMouseProcessing(m_player, 0);
        IggyPlayerConfigureGCBehavior(m_player, OnGarbageCollect, 0);
    }
}

__forceinline void COggyPlayer::CreateSampler() {
    m_sampler = nullptr;
    GE::EngineLock lock;
    GE::SamplerCreationDesc desc;
    desc.filter_min = 2;
    desc.filter_mag = 2;
    desc.address_u = 1;
    desc.address_v = 1;
    GE::CreateSampler(desc, &m_sampler, nullptr);
}

COggyPlayer::COggyPlayer(COggyManager* manager, const void* movie, unsigned int movie_size, const void* textures,
                         unsigned int textures_size, const void* names, unsigned int names_size)
    : m_manager(manager), m_monitor(0), m_delete_callback(nullptr), m_has_viewport(false), m_viewport() {
    Reset();
    m_player = IggyPlayerCreateFromMemory(movie, movie_size, m_manager->GetPlayerConfig());
    if (m_player) {
        IggyPlayerSetUserdata(m_player, nullptr);
        IggyPlayerInitializeAndTickRS(m_player);
        IggyPlayerPlay(m_player);
        if (textures && textures_size) {
            if (names && names_size) {
                m_texture.Load(textures, textures_size, names, names_size, IggyPlayerGetGeneric(m_player));
            } else {
                m_texture.Load(textures, textures_size, IggyPlayerGetGeneric(m_player));
            }
        }
    }
    SetUp();
    CreateSampler();
    m_release_requested = 0;
    m_draw_countdown = 0;
    m_gc_ticks = 0.0f;
}

COggyPlayer::COggyPlayer(COggyManager* manager, const void* movie, unsigned int movie_size)
    : m_manager(manager), m_monitor(0), m_delete_callback(nullptr), m_has_viewport(false), m_viewport() {
    Reset();
    Open(movie, movie_size);
    SetUp();
    CreateSampler();
    m_release_requested = 0;
    m_draw_countdown = 0;
    m_gc_ticks = 0.0f;
}

inline COggyPlayer::~COggyPlayer() {
    if (m_player) {
        IggyPlayerDestroy(m_player);
        m_player = nullptr;
    }
    if (m_texture.IsLoaded()) m_texture.Release();
    {
        GE::EngineLock lock;
        if (m_sampler) {
            m_sampler->Release();
            m_sampler = nullptr;
        }
    }
    OggyDeleteCallback callback = m_delete_callback;
    if (callback) {
        m_delete_callback = nullptr;
        callback(this);
    }
}

void COggyPlayer::Release() {
    m_manager->ReleaseMovie(reinterpret_cast<Game::Common::OggyUiPrefix*>(this));
}

__forceinline void COggyPlayer::ApplyView() {
    const Afx::ScreenInfo info = *Afx::IFramework::GetInstance()->DoGetScreenInfo(0);
    IggyPlayerSetDisplaySize(m_player, info.viewport_width, info.viewport_height);
    IggyPlayerSetStageSize(m_player, m_stage_width, m_stage_height);
    IggyPlayerSetRootTransform(m_player, m_transform, m_x, m_y);
}

__forceinline void COggyPlayer::NotifyTick(int* force_tick) {
    if (m_listeners_enabled && m_listeners[0]) m_listeners[0]->OnTick(this, force_tick);
    if (m_listeners_enabled && m_listeners[1]) m_listeners[1]->OnTick(this, force_tick);
}

// The library asks the manager for text and textures while a movie runs, so
// the movie's selection is installed around every call that runs script.
__forceinline void COggyPlayer::BeginCall() {
    if (HasTextTranslate()) {
        m_manager->SelectTextTranslate(GetTextTranslate());
    } else {
        m_manager->ClearTextTranslate();
    }
    if (HasTextureSet()) {
        m_manager->SelectTextureSet(GetTextureSet());
    } else {
        m_manager->ClearTextureSet();
    }
}

__forceinline void COggyPlayer::EndCall() {
    if (HasTextTranslate()) m_manager->ClearTextTranslate();
    if (HasTextureSet()) m_manager->ClearTextureSet();
}

void COggyPlayer::Advance() {
    if (m_player) {
        COggyMutexLocker lock(m_manager->GetMutex());
        ApplyView();
        float elapsed = Afx::IFramework::GetInstance()->vf20()->GetElapsedTime();
        float rate = IggyPlayerProperties(m_player)->movie_frame_rate;
        float ticks = rate * elapsed;
        m_pending_ticks += ticks;
        m_gc_ticks += ticks;
        int force_tick = 0;
        NotifyTick(&force_tick);
        BeginCall();
        while (m_pending_ticks >= 1.0f || force_tick) {
            IggyPlayerTickRS(m_player);
            m_pending_ticks -= 1.0f;
            force_tick = 0;
        }
        if (m_gc_ticks >= rate) {
            CollectGarbage();
            m_gc_ticks = 0.0f;
        }
        EndCall();
    }
}

void COggyPlayer::AdvanceTicks(unsigned int count) {
    m_pending_ticks = 0.0f;
    if (m_player) {
        ApplyView();
        int force_tick = 0;
        NotifyTick(&force_tick);
        COggyMutexLocker lock(m_manager->GetMutex());
        BeginCall();
        for (unsigned int i = 0; i < count; ++i) IggyPlayerTickRS(m_player);
        EndCall();
    }
}

void COggyPlayer::Display() {
    if (m_player) {
        ApplyView();
        float elapsed = Afx::IFramework::GetInstance()->vf20()->GetElapsedTime();
        m_pending_ticks += elapsed * IggyPlayerProperties(m_player)->movie_frame_rate;
        int force_tick = 0;
        if (m_pending_ticks >= 1.0f) NotifyTick(&force_tick);
        COggyMutexLocker lock(m_manager->GetMutex());
        BeginCall();
        while (m_pending_ticks >= 1.0f) {
            IggyPlayerTickRS(m_player);
            m_pending_ticks -= 1.0f;
        }
        EndCall();
    }
}

void COggyPlayer::Draw(void* context) {
    if (m_player) {
        m_manager->QueueDraw(context, this, nullptr, nullptr, nullptr, nullptr, 0, 0, nullptr);
        m_draw_countdown = 3;
    }
}

void COggyPlayer::DrawRegion(void* context, OggyDrawCallback callback, void* payload, void* region_a,
                             void* region_b, int unknown6, int unknown7, const OggyRect* clip) {
    if (m_player) {
        // left, top, right and bottom in pixels of the viewport
        OggyRect scaled(0, 0, 0, 0);
        if (clip) {
            int width;
            int height;
            if (m_has_viewport) {
                width = m_viewport.width;
                height = m_viewport.height;
            } else {
                const Afx::ScreenInfo* info = Afx::IFramework::GetInstance()->DoGetScreenInfo(0);
                width = info->viewport_width;
                height = info->viewport_height;
            }
            const int left = static_cast<unsigned int>(clip->x * width) / static_cast<unsigned int>(m_stage_width);
            const int top = static_cast<unsigned int>(clip->y * height) / static_cast<unsigned int>(m_stage_height);
            const int right =
                static_cast<unsigned int>(clip->width * width) / static_cast<unsigned int>(m_stage_width);
            const int bottom =
                static_cast<unsigned int>(clip->height * height) / static_cast<unsigned int>(m_stage_height);
            scaled.x = left < 0 ? 0 : (left > width ? width : left);
            scaled.y = top < 0 ? 0 : (top > height ? height : top);
            scaled.width = right < 0 ? 0 : (right > width ? width : right);
            scaled.height = bottom < 0 ? 0 : (bottom > height ? height : bottom);
            if (scaled.x < scaled.width && scaled.y < scaled.height) {
                clip = &scaled;
            } else {
                return;
            }
        }
        m_manager->QueueDraw(context, this, callback, payload, region_a, region_b, unknown6, unknown7, clip);
        m_draw_countdown = 3;
    }
}

void COggyPlayer::Lock() {
    m_monitor.Lock();
}

void COggyPlayer::Unlock() {
    m_monitor.Unlock();
}

void COggyPlayer::FlushAll() {
    if (m_player) {
        COggyMutexLocker lock(m_manager->GetMutex());
        IggyPlayerFlushAll(m_player);
    }
}

int COggyPlayer::GetMovieWidth() const {
    return m_movie_width;
}

int COggyPlayer::GetMovieHeight() const {
    return m_movie_height;
}

void COggyPlayer::SetStageSize(int width, int height) {
    m_stage_width = width;
    m_stage_height = height;
}

int COggyPlayer::GetStageWidth() const {
    return m_stage_width;
}

int COggyPlayer::GetStageHeight() const {
    return m_stage_height;
}

void COggyPlayer::SetPosition(float x, float y) {
    m_x = x;
    m_y = y;
}

float COggyPlayer::GetPositionX() const {
    return m_x;
}

float COggyPlayer::GetPositionY() const {
    return m_y;
}

void COggyPlayer::SetTransform(float m00, float m01, float m10, float m11) {
    m_transform[0] = m00;
    m_transform[1] = m01;
    m_transform[2] = m10;
    m_transform[3] = m11;
}

void COggyPlayer::SetTransform(const float* matrix) {
    m_transform[0] = matrix[0];
    m_transform[1] = matrix[1];
    m_transform[2] = matrix[2];
    m_transform[3] = matrix[3];
}

const float* COggyPlayer::GetTransform() const {
    return m_transform;
}

void COggyPlayer::SetTextTranslate(int enable, int index) {
    m_text_translate = !enable ? -1 : index;
}

int COggyPlayer::HasTextTranslate() const {
    return m_text_translate != -1;
}

int COggyPlayer::GetTextTranslate() const {
    return HasTextTranslate() ? m_text_translate : 0;
}

void COggyPlayer::SetTextureSet(int enable, int index) {
    m_texture_set = !enable ? -1 : index;
}

int COggyPlayer::HasTextureSet() const {
    return m_texture_set != -1;
}

int COggyPlayer::GetTextureSet() const {
    return HasTextureSet() ? m_texture_set : 0;
}

void COggyPlayer::BindSampler(GE::DeviceBase* device, unsigned int slot) {
    if (device && m_sampler) device->SetSampler(static_cast<GE::ShaderStage>(4), slot, m_sampler);
}

void COggyPlayer::SetTickListener0(IOggyTickListener* listener) {
    m_listeners[0] = listener;
}

void COggyPlayer::SetTickListener1(IOggyTickListener* listener) {
    m_listeners[1] = listener;
}

void COggyPlayer::SetTickListenersEnabled(int enable) {
    m_listeners_enabled = enable;
}

int COggyPlayer::GetTickListenersEnabled() const {
    return m_listeners_enabled;
}

void COggyPlayer::ResetFontCaching() {
    SetFontCaching(0, 0, 0, 0);
}

void COggyPlayer::SetFontCaching(int first, int second, int third, int fourth) {
    if (m_player) {
        COggyMutexLocker lock(m_manager->GetMutex());
        IggyPlayerSetBitmapFontCaching(m_player, first, second, third, fourth);
    }
}

Iggy* COggyPlayer::GetHandle33() const {
    return m_player;
}

Iggy* COggyPlayer::GetHandle34() const {
    return m_player;
}

void COggyPlayer::SetEventCallback(OggyEventCallback callback, void* context) {
    m_event_callback = callback;
    m_event_context = context;
}

void COggyPlayer::OnEvent(void* event) {
    if (m_event_callback) m_event_callback(event, this, m_event_context);
}

std::uintptr_t COggyPlayer::Lookup(const char* name) {
    if (!m_player) return 0;
    COggyMutexLocker lock(m_manager->GetMutex());
    return IggyPlayerCreateFastNameUTF8(m_player, name, static_cast<int>(std::strlen(name)));
}

int COggyPlayer::Invoke(const char* name, void* result, int count, const void* arguments) {
    COggyMutexLocker lock(m_manager->GetMutex());
    return InvokeMember(Lookup(name), result, count, arguments);
}

int COggyPlayer::InvokeMember(std::uintptr_t member, void* result, int count, const void* arguments) {
    if (!m_player) return 0;
    int error;
    {
        COggyMutexLocker lock(m_manager->GetMutex());
        BeginCall();
        error = IggyPlayerCallFunctionRS(m_player, result, member, count, arguments);
        EndCall();
    }
    return error == 0;
}

void COggyPlayer::CollectGarbage() {
    if (m_player) IggyPlayerGarbageCollect(m_player, 100);
}

void COggyPlayer::SetDeleteCallback(OggyDeleteCallback callback) {
    m_delete_callback = callback;
}

int COggyPlayer::HasViewport() const {
    return m_has_viewport;
}

void COggyPlayer::EnableViewport(int enable) {
    m_has_viewport = enable != 0;
}

void COggyPlayer::GetViewport(int* x, int* y, int* width, int* height) const {
    *x = m_viewport.x;
    *y = m_viewport.y;
    *width = m_viewport.width;
    *height = m_viewport.height;
}

void COggyPlayer::SetViewport(int x, int y, int width, int height) {
    m_viewport = OggyRect(x, y, width, height);
}

void COggyPlayer::RequestRelease() {
    m_release_requested = 1;
}

int COggyPlayer::IsReleasable() const {
    return m_release_requested && m_draw_countdown == 0;
}

void COggyPlayer::CountDownDraw() {
    if (m_draw_countdown) --m_draw_countdown;
}

int COggyPlayer::IsReleaseRequested() const {
    return m_release_requested != 0;
}

}  // namespace XG
