#include "XG/OggyManager.h"
#include <cstring>
#include "Afx/IFramework.h"
#include "Eva/EmDrawContext.h"
#include "GE/Device.h"
#include "GE/DrawUtil.h"
#include "GE/ShaderUtil.h"
#include "XG/COggyGDraw.h"
#include "XG/COggyLibrary.h"
#include "XG/COggyPlayer.h"
#include "XG/Heap.h"
#include "XG/Thread.h"

// A call from script into the game. GUESS: names; only the parts read here.
struct OggyExternalCall {
    const char* name;
    int name_length;
    int unknown0c;
    int argument_count;
    int unknown14;
    int argument_type;
    int unknown1c;
    void* unknown20;
    double number;
};

// Movie library entry points this wrapper calls. GUESS: parameter names.
extern "C" {
typedef int (*IggyTranslateFunction)(void* context, const XG::OggyText* text, XG::OggyText* result,
                                     const XG::OggyTextFormat* format);
typedef void (*IggyFreeTextFunction)(void* context, void* text);
typedef void* (*IggyCreateTextureFunction)(void* context, const wchar_t* name, int* width, int* height,
                                             void** destroy);
typedef void (*IggyDestroyTextureFunction)(void* context, void* destroy, void* texture);
typedef void (*IggyMessageFunction)(void* context, Iggy* player, const char* message);
typedef int (*IggyExternalFunction)(void* context, Iggy* player, OggyExternalCall* call);

__declspec(dllimport) void IggyInit(XG::OggyAllocatorCallbacks* allocator);
__declspec(dllimport) void IggyShutdown();
__declspec(dllimport) void IggyConfigureBool(int property, int value);
__declspec(dllimport) void IggyFastTextFilterEffects(int enable);
__declspec(dllimport) void IggyForceBitmapSmoothing(int enable);
__declspec(dllimport) void IggySetGDraw(void* functions);
__declspec(dllimport) void IggySetWarningCallback(IggyMessageFunction callback, void* context);
__declspec(dllimport) void IggySetTraceCallbackUTF8(IggyMessageFunction callback, void* context);
__declspec(dllimport) void IggySetAS3ExternalFunctionCallbackUTF8(IggyExternalFunction callback, void* context);
__declspec(dllimport) void IggySetTextfieldTranslationFunctionUTF16(IggyTranslateFunction translate,
                                                                    void* translate_context,
                                                                    IggyFreeTextFunction free, void* free_context);
__declspec(dllimport) void IggySetTextureSubstitutionCallbacks(IggyCreateTextureFunction create,
                                                               IggyDestroyTextureFunction destroy, void* context);
__declspec(dllimport) void IggyFontInstallTruetypeUTF8(const void* data, int index, const char* name,
                                                       int name_length, unsigned int flags);
__declspec(dllimport) void IggyFontSetIndirectUTF8(const char* name, int name_length, unsigned int flags,
                                                   const char* target, int target_length,
                                                   unsigned int target_flags);
__declspec(dllimport) void IggyPlayerDrawTilesStart(Iggy* player);
__declspec(dllimport) void IggyPlayerDrawTile(Iggy* player, int left, int top, int right, int bottom, int border);
__declspec(dllimport) void IggyPlayerDrawTilesEnd(Iggy* player);
}

namespace XG {

typedef int (*ThreadCheck)(void* context);
void sub_140036870(ThreadCheck check, void* context);  // GUESS: installs the check for calls from the wrong thread

bool dat_14158ceac;  // a movie is asking for a name

namespace {

void OnMessage(void*, Iggy*, const char*) {}

__forceinline void InstallTextTranslate(COggyTextTranslate* texts) {
    IggySetTextfieldTranslationFunctionUTF16(COggyTextTranslate::Translate, texts, COggyTextTranslate::FreeText,
                                             nullptr);
}

__forceinline void RemoveTextTranslate() {
    IggySetTextfieldTranslationFunctionUTF16(nullptr, nullptr, nullptr, nullptr);
}

__forceinline void InstallTextureSet(COggyTextureSubstitution* textures) {
    IggySetTextureSubstitutionCallbacks(COggyTextureSubstitution::CreateTexture,
                                        COggyTextureSubstitution::DestroyTexture, textures);
}

__forceinline unsigned int FontFlags(int bold, int italic) {
    unsigned int flags = 0;
    if (bold) flags |= 1;
    if (italic) flags |= 2;
    return flags;
}

// The 16-byte header the device puts before a command, then the payload.
struct DrawPayload {
    OggyPlayer* player;
    OggyDrawCallback callback;
    void* payload;
    void* region_a;
    void* region_b;
    int x;
    int y;
    OggyRect clip;  // left, top, right, bottom
    COggyManager* manager;
};
static_assert(sizeof(DrawPayload) == 0x48, "DrawPayload size");

struct DrawCommandData {
    unsigned __int64 header[2];
    DrawPayload draw;
};

struct SyncPayload {
    COggyManager* manager;
};

struct SyncCommandData {
    unsigned __int64 header[2];
    SyncPayload sync;
};

}  // namespace

COggyManager::COggyManager() {
    m_initialized = 0;
    m_owner_thread = 0;
    m_event_hook = nullptr;
    m_event_hook_context = nullptr;
    m_text_translate_count = 0;
    m_text_translates = nullptr;
    m_texture_set_count = 0;
    m_texture_sets = nullptr;
    m_movies = nullptr;
    m_movie_capacity = 0;
    m_movie_count = 0;
    m_libraries = nullptr;
    m_library_capacity = 0;
    m_library_count = 0;
    m_allocator = nullptr;
    m_draw_command = 0xffffffff;
    m_sync_command = 0xffffffff;
    m_drawing = 0;
}

inline COggyManager::~COggyManager() {
    Finalize();
}

// Calls from script reach the hook first, then the movie they come from.
int COggyManager::ExternalAS3Callback(void* context, Iggy* player, OggyExternalCall* call) {
    COggyManager* manager = static_cast<COggyManager*>(context);
    if (!sub_140790760() || !manager) return 1;
    if (manager->m_event_hook && manager->m_event_hook(call, player, manager->m_event_hook_context)) return 1;
    for (unsigned int i = 0; i < manager->GetMovieCount(); ++i) {
        COggyPlayer* movie = static_cast<COggyPlayer*>(manager->GetMovie(i));
        if (std::strcmp(call->name, "entering_name_input_mode") == 0) {
            const bool entering = call->number != 0.0;
            dat_14158ceac = entering;
        }
        if (movie->GetHandle34() == player) {
            movie->OnEvent(call);
            break;
        }
    }
    return 1;
}

void COggyManager::Initialize(unsigned int capacity) {
    Finalize();
    m_movie_capacity = capacity;
    m_movie_count = 0;
    m_movies = new (nullptr, -1, nullptr) COggyPlayer*[capacity];
    std::memset(m_movies, 0, sizeof(COggyPlayer*) * m_movie_capacity);
    m_library_capacity = capacity;
    m_library_count = 0;
    m_libraries = new (nullptr, -1, nullptr) COggyLibrary*[capacity];
    std::memset(m_libraries, 0, sizeof(COggyLibrary*) * m_library_capacity);

    m_allocator = new (nullptr, -1, nullptr) COggyAllocator;
    m_allocator->Initialize();
    OggyAllocatorCallbacks callbacks;
    m_allocator->GetCallbacks(&callbacks);
    IggyInit(&callbacks);
    IggyConfigureBool(1, 1);
    IggyConfigureBool(3, 1);
    IggyConfigureBool(4, 1);
    IggyConfigureBool(2, 0);
    IggyFastTextFilterEffects(0);
    IggyForceBitmapSmoothing(1);

    sub_140791f90();
    sub_1407921b0()->Create();
    IggySetGDraw(sub_1407921b0()->GetFunctions());
    IggySetWarningCallback(OnMessage, this);
    IggySetTraceCallbackUTF8(OnMessage, this);
    IggySetAS3ExternalFunctionCallbackUTF8(ExternalAS3Callback, this);
    m_draw_command = GE::Engine::GetInstance()->RegisterUserCommand(DrawCommand);
    m_sync_command = GE::Engine::GetInstance()->RegisterUserCommand(SyncCommand);

    m_player_config.allocator = callbacks;
    m_player_config.unknown48 = 0;
    m_player_config.unknown18 = 0;
    m_player_config.unknown1c = 0x4000;
    m_player_config.unknown20 = 0x2000;
    m_player_config.unknown24 = 0;
    m_player_config.unknown28 = 0x2000;
    m_player_config.unknown2c = 0x20000;
    m_player_config.unknown30 = 0x800;
    m_player_config.unknown34 = 0;
    m_player_config.unknown38 = nullptr;
    m_player_config.unknown40 = nullptr;
    m_player_config.unknown54 = 200;
    m_player_config.unknown5c = 2.0f;
    m_player_config.unknown58 = 0.125f;
    m_unknownc8 = 2.0f;
    m_player_config.unknown50 = 0x2000;
    m_initialized = 1;
}

void COggyManager::Finalize() {
    if (!m_initialized) return;
    COggyMutexLocker lock(&m_mutex);
    if (m_draw_command != 0xffffffff) {
        GE::Engine::GetInstance()->UnregisterUserCommand(m_draw_command);
        m_draw_command = 0xffffffff;
    }
    if (m_sync_command != 0xffffffff) {
        GE::Engine::GetInstance()->UnregisterUserCommand(m_sync_command);
        m_sync_command = 0xffffffff;
    }
    for (unsigned int i = 0; i < m_movie_capacity; ++i) {
        if (m_movies[i]) {
            delete m_movies[i];
            m_movies[i] = nullptr;
        }
    }
    XG_SAFE_DELETE_ARRAY(m_movies);
    m_movie_capacity = 0;
    m_movie_count = 0;
    for (unsigned int i = 0; i < m_library_capacity; ++i) {
        if (m_libraries[i]) {
            delete m_libraries[i];
            m_libraries[i] = nullptr;
        }
    }
    XG_SAFE_DELETE_ARRAY(m_libraries);
    m_library_capacity = 0;
    m_library_count = 0;
    sub_1407921b0()->Destroy();
    sub_140792020();
    IggyShutdown();
    if (m_allocator) {
        delete m_allocator;
        m_allocator = nullptr;
    }
    SetTextureSetCount(0);
    SetTextTranslateCount(0);
    m_event_hook = nullptr;
    m_event_hook_context = nullptr;
    sub_140036870(nullptr, nullptr);
    m_initialized = 0;
    m_owner_thread = 0;
    m_drawing = 0;
}

void COggyManager::vf03() {}

int COggyManager::IsInitialized() const {
    return m_initialized;
}

// Deletes what was released once its queued draws are done; the last entry
// takes the free place.
void COggyManager::Update() {
    if (!IsInitialized()) return;
    COggyMutexLocker lock(&m_mutex);
    for (unsigned int i = 0; i < m_movie_count;) {
        COggyPlayer* movie = m_movies[i];
        if (movie->IsReleasable()) {
            delete movie;
            if (i < m_movie_count - 1) {
                m_movies[i] = m_movies[m_movie_count - 1];
                m_movies[m_movie_count - 1] = nullptr;
                --m_movie_count;
            } else {
                m_movies[i] = nullptr;
                --m_movie_count;
            }
        } else {
            movie->CountDownDraw();
            ++i;
        }
    }
    for (unsigned int i = 0; i < m_library_count;) {
        COggyLibrary* library = m_libraries[i];
        if (library->IsReleasable()) {
            delete library;
            if (i < m_library_count - 1) {
                m_libraries[i] = m_libraries[m_library_count - 1];
                m_libraries[m_library_count - 1] = nullptr;
                --m_library_count;
            } else {
                m_libraries[i] = nullptr;
                --m_library_count;
            }
        } else {
            library->CountDown();
            ++i;
        }
    }
    if (m_drawing) {
        for (unsigned int i = 0; i < m_texture_set_count; ++i) m_texture_sets[i].Update();
        sub_1407921b0()->vf13();
        m_drawing = 0;
    }
}

void COggyManager::SetOwnerThread(unsigned int thread_id) {
    m_owner_thread = thread_id;
    sub_140036870(IsOwnerThread, this);
}

int COggyManager::IsOwnerThread(void* manager) {
    return ThreadGetID() == static_cast<COggyManager*>(manager)->m_owner_thread;
}

void COggyManager::InstallFont(const void* data, int index, const char* name, int bold, int italic) {
    IggyFontInstallTruetypeUTF8(data, index, name, -1, FontFlags(bold, italic));
}

void COggyManager::SetIndirectFont(const char* name, int bold, int italic, const char* target, int target_bold,
                                   int target_italic) {
    const unsigned int flags = FontFlags(bold, italic);
    const unsigned int target_flags = FontFlags(target_bold, target_italic);
    IggyFontSetIndirectUTF8(name, -1, flags, target, -1, target_flags);
}

void COggyManager::SetEventHook(OggyEventHook hook, void* context) {
    m_event_hook = hook;
    m_event_hook_context = context;
}

void COggyManager::SetTextTranslateCount(unsigned int count) {
    XG_SAFE_DELETE_ARRAY(m_text_translates);
    m_text_translate_count = 0;
    if (count) {
        m_text_translate_count = count;
        m_text_translates = new (nullptr, -1, nullptr) COggyTextTranslate[count];
    }
}

unsigned int COggyManager::GetTextTranslateCount() const {
    return m_text_translate_count;
}

const OggyTextTranslate* COggyManager::GetConstTextTranslate(unsigned int index) const {
    return &m_text_translates[index];
}

OggyTextTranslate* COggyManager::vf12(int index) {
    return &m_text_translates[static_cast<unsigned int>(index)];
}

void COggyManager::ResetTextTranslates() {
    SetTextTranslateCount(m_text_translate_count);
}

void COggyManager::SetTextureSetCount(unsigned int count) {
    if (count != m_texture_set_count) {
        XG_SAFE_DELETE_ARRAY(m_texture_sets);
        m_texture_set_count = 0;
        if (count) {
            m_texture_set_count = count;
            m_texture_sets = new (nullptr, -1, nullptr) COggyTextureSubstitution[count];
        }
    } else {
        for (unsigned int i = 0; i < m_texture_set_count; ++i) m_texture_sets[i].SetCount(0);
    }
}

unsigned int COggyManager::GetTextureSetCount() const {
    return m_texture_set_count;
}

const OggyTextureSubstitution* COggyManager::GetConstTextureSet(unsigned int index) const {
    return &m_texture_sets[index];
}

OggyTextureSubstitution* COggyManager::GetTextureSet(int index) {
    return &m_texture_sets[static_cast<unsigned int>(index)];
}

void COggyManager::ResetTextureSets() {
    SetTextureSetCount(m_texture_set_count);
}

void COggyManager::SelectTextTranslate(int index) {
    InstallTextTranslate(&m_text_translates[static_cast<unsigned int>(index)]);
}

void COggyManager::ClearTextTranslate() {
    RemoveTextTranslate();
}

void COggyManager::SelectTextureSet(int index) {
    InstallTextureSet(&m_texture_sets[static_cast<unsigned int>(index)]);
}

void COggyManager::ClearTextureSet() {
    InstallTextureSet(nullptr);
}

OggyPlayer* COggyManager::CreateMovieFromData(const void* movie, unsigned int movie_size) {
    if (m_movie_count >= m_movie_capacity) return nullptr;
    COggyMutexLocker lock(&m_mutex);
    RemoveTextTranslate();
    InstallTextureSet(nullptr);
    m_movies[m_movie_count] = new (nullptr, -1, nullptr) COggyPlayer(this, movie, movie_size);
    ++m_movie_count;
    return m_movies[m_movie_count - 1];
}

OggyPlayer* COggyManager::CreateMovieWithSelection(const void* movie, unsigned int movie_size,
                                                   unsigned int text_translate, unsigned int texture_set) {
    if (m_movie_count >= m_movie_capacity) return nullptr;
    COggyMutexLocker lock(&m_mutex);
    if (text_translate < GetTextTranslateCount()) {
        InstallTextTranslate(&m_text_translates[text_translate]);
    } else {
        RemoveTextTranslate();
    }
    if (texture_set < GetTextureSetCount()) {
        InstallTextureSet(&m_texture_sets[texture_set]);
    } else {
        InstallTextureSet(nullptr);
    }
    m_movies[m_movie_count] = new (nullptr, -1, nullptr) COggyPlayer(this, movie, movie_size);
    if (text_translate < GetTextTranslateCount()) m_movies[m_movie_count]->SetTextTranslate(1, text_translate);
    if (texture_set < GetTextureSetCount()) m_movies[m_movie_count]->SetTextureSet(1, texture_set);
    ++m_movie_count;
    RemoveTextTranslate();
    InstallTextureSet(nullptr);
    return m_movies[m_movie_count - 1];
}

Game::Common::OggyUiPrefix* COggyManager::CreateMovie(const void* movie, unsigned int movie_size,
                                                     const void* textures, unsigned int texture_size) {
    return reinterpret_cast<Game::Common::OggyUiPrefix*>(
        CreateNamedMovie(movie, movie_size, textures, texture_size, nullptr, 0));
}

OggyPlayer* COggyManager::CreateMovieWithSets(const void* movie, unsigned int movie_size, const void* textures,
                                              unsigned int texture_size, unsigned int text_translate,
                                              unsigned int texture_set) {
    return CreateNamedMovieWithSets(movie, movie_size, textures, texture_size, nullptr, 0, text_translate,
                                    texture_set);
}

OggyPlayer* COggyManager::CreateNamedMovie(const void* movie, unsigned int movie_size, const void* textures,
                                           unsigned int texture_size, const void* names, unsigned int names_size) {
    if (m_movie_count >= m_movie_capacity) return nullptr;
    COggyMutexLocker lock(&m_mutex);
    RemoveTextTranslate();
    InstallTextureSet(nullptr);
    m_movies[m_movie_count] = new (nullptr, -1, nullptr) COggyPlayer(this, movie, movie_size, textures, texture_size, names, names_size);
    ++m_movie_count;
    return m_movies[m_movie_count - 1];
}

OggyPlayer* COggyManager::CreateNamedMovieWithSets(const void* movie, unsigned int movie_size, const void* textures,
                                                   unsigned int texture_size, const void* names,
                                                   unsigned int names_size, unsigned int text_translate,
                                                   unsigned int texture_set) {
    if (m_movie_count >= m_movie_capacity) return nullptr;
    COggyMutexLocker lock(&m_mutex);
    if (text_translate < GetTextTranslateCount()) {
        InstallTextTranslate(&m_text_translates[text_translate]);
    } else {
        RemoveTextTranslate();
    }
    if (texture_set < GetTextureSetCount()) {
        InstallTextureSet(&m_texture_sets[texture_set]);
    } else {
        InstallTextureSet(nullptr);
    }
    m_movies[m_movie_count] = new (nullptr, -1, nullptr) COggyPlayer(this, movie, movie_size, textures, texture_size, names, names_size);
    if (text_translate < GetTextTranslateCount()) m_movies[m_movie_count]->SetTextTranslate(1, text_translate);
    if (texture_set < GetTextureSetCount()) m_movies[m_movie_count]->SetTextureSet(1, texture_set);
    ++m_movie_count;
    RemoveTextTranslate();
    InstallTextureSet(nullptr);
    return m_movies[m_movie_count - 1];
}

void COggyManager::ReleaseMovie(Game::Common::OggyUiPrefix* movie) {
    reinterpret_cast<COggyPlayer*>(movie)->RequestRelease();
}

unsigned int COggyManager::GetMovieCount() const {
    return m_movie_count;
}

const OggyPlayer* COggyManager::GetConstMovie(unsigned int index) const {
    return m_movies[index];
}

OggyPlayer* COggyManager::GetMovie(unsigned int index) {
    return m_movies[index];
}

OggyLibrary* COggyManager::CreateLibrary(const void* name, const void* movie, unsigned int movie_size) {
    if (m_library_count >= m_library_capacity) return nullptr;
    COggyMutexLocker lock(&m_mutex);
    RemoveTextTranslate();
    InstallTextureSet(nullptr);
    m_libraries[m_library_count] = new (nullptr, -1, nullptr) COggyLibrary(this, name, movie, movie_size);
    ++m_library_count;
    return m_libraries[m_library_count - 1];
}

OggyLibrary* COggyManager::CreateTexturedLibrary(const void* name, const void* movie, unsigned int movie_size,
                                                 const void* textures, unsigned int texture_size) {
    return CreateNamedLibrary(name, movie, movie_size, textures, texture_size, nullptr, 0);
}

OggyLibrary* COggyManager::CreateNamedLibrary(const void* name, const void* movie, unsigned int movie_size,
                                              const void* textures, unsigned int texture_size, const void* names,
                                              unsigned int names_size) {
    if (m_library_count >= m_library_capacity) return nullptr;
    COggyMutexLocker lock(&m_mutex);
    RemoveTextTranslate();
    InstallTextureSet(nullptr);
    m_libraries[m_library_count] =
        new (nullptr, -1, nullptr) COggyLibrary(this, name, movie, movie_size, textures, texture_size, names, names_size);
    ++m_library_count;
    return m_libraries[m_library_count - 1];
}

void COggyManager::ReleaseLibrary(OggyLibrary* library) {
    static_cast<COggyLibrary*>(library)->RequestRelease();
}

unsigned int COggyManager::GetLibraryCount() const {
    return m_library_count;
}

const OggyLibrary* COggyManager::GetConstLibrary(unsigned int index) const {
    return m_libraries[index];
}

OggyLibrary* COggyManager::GetLibrary(unsigned int index) {
    return m_libraries[index];
}

void COggyManager::BeginDraw(GE::DeviceWin32Dx11*) {}

void COggyManager::SetDevice(GE::DeviceWin32Dx11* device) {
    GE::ShaderUtil::SetGeDevice(device);
    GE::DrawUtil::SetGeDevice(device);
}

void COggyManager::QueueDraw(void* context, COggyPlayer* player, void (*callback)(void* player, void* payload),
                             void* payload, void* region_a, void* region_b, int unknown6, int unknown7,
                             const OggyRect* clip) {
    GE::DeviceWin32Dx11* device = static_cast<Eva::EmDrawContext*>(context)->GetGeDevice();
    device->SetCullFace(0);
    DrawPayload* draw = static_cast<DrawPayload*>(device->SetUserCommand(m_draw_command, sizeof(DrawPayload)));
    draw->player = player;
    draw->callback = callback;
    draw->payload = payload;
    draw->region_a = region_a;
    draw->region_b = region_b;
    draw->x = unknown6;
    draw->y = unknown7;
    if (clip) {
        draw->clip = *clip;
    } else {
        draw->clip.x = 0;
        draw->clip.y = 0;
        draw->clip.width = 0;
        draw->clip.height = 0;
    }
    draw->manager = this;
    device->ResetSurface(0);
    const Afx::ScreenInfo* info = Afx::IFramework::GetInstance()->DoGetScreenInfo(0);
    device->SetViewport(info->viewport_x, info->viewport_y, info->viewport_width, info->viewport_height, 0.0f, 1.0f);
}

void COggyManager::QueueSync(Eva::EmDrawContext* context) {
    GE::DeviceWin32Dx11* device = context->GetGeDevice();
    SyncPayload* sync = static_cast<SyncPayload*>(device->SetUserCommand(m_sync_command, sizeof(SyncPayload)));
    sync->manager = this;
    device->ResetSurface(0);
    const Afx::ScreenInfo* info = Afx::IFramework::GetInstance()->DoGetScreenInfo(0);
    device->SetViewport(info->viewport_x, info->viewport_y, info->viewport_width, info->viewport_height, 0.0f, 1.0f);
}

// Runs on the thread that plays back the device commands.
unsigned int COggyManager::DrawCommand(const unsigned __int64* command) {
    const DrawPayload& draw = reinterpret_cast<const DrawCommandData*>(command)->draw;
    OggyGDraw* renderer = sub_1407921b0();
    draw.player->Lock();
    draw.manager->m_mutex.Lock();
    COggyPlayer* movie = dynamic_cast<COggyPlayer*>(draw.player);
    if (movie && movie->IsReleaseRequested()) {
        draw.manager->m_mutex.Unlock();
        draw.player->Unlock();
        return 0;
    }
    Iggy* handle = draw.player->GetHandle34();
    if (!draw.manager->m_drawing) {
        renderer->vf03();
        renderer->SetTarget(draw.region_a, draw.region_b, draw.x, draw.y);
        draw.manager->m_drawing = 1;
    } else if (renderer->IsTargetChanged(draw.region_a, draw.region_b, draw.x, draw.y)) {
        renderer->vf12();
        renderer->SetTarget(draw.region_a, draw.region_b, draw.x, draw.y);
    } else {
        renderer->vf12();
    }
    if (draw.callback) {
        draw.callback(handle, draw.payload);
    } else {
        const Afx::ScreenInfo* info = Afx::IFramework::GetInstance()->DoGetScreenInfo(0);
        int width = info->viewport_width;
        int height = info->viewport_height;
        if (draw.clip.x < draw.clip.width && draw.clip.y < draw.clip.height) {
            sub_1407921b0()->SetTileOrigin(draw.x + draw.clip.x, draw.y + draw.clip.y);
            IggyPlayerDrawTilesStart(handle);
            IggyPlayerDrawTile(handle, draw.clip.x, draw.clip.y, draw.clip.width, draw.clip.height, 0);
            IggyPlayerDrawTilesEnd(handle);
            sub_1407921b0()->ResetTileOrigin();
        } else {
            IggyPlayerDrawTilesStart(handle);
            IggyPlayerDrawTile(handle, 0, 0, width, height, 0);
            IggyPlayerDrawTilesEnd(handle);
        }
    }
    renderer->vf11();
    draw.manager->m_mutex.Unlock();
    draw.player->Unlock();
    return 0;
}

// Waits until no other thread is inside the library.
unsigned int COggyManager::SyncCommand(const unsigned __int64* command) {
    COggyMutexLocker lock(&reinterpret_cast<const SyncCommandData*>(command)->sync.manager->m_mutex);
    return 0;
}

void COggyManager::OnLostDevice() {
    sub_1407921b0()->vf15();
}

int COggyManager::OnResetDevice() {
    sub_1407921b0()->vf16();
    return 0;
}

void COggyManager::CollectGarbage() {
    if (!IsInitialized()) return;
    COggyMutexLocker lock(&m_mutex);
    for (unsigned int i = 0; i < m_movie_count; ++i) m_movies[i]->CollectGarbage();
}

void COggyManager::SetTickListenersEnabled(int enable) {
    for (unsigned int i = 0; i < GetMovieCount(); ++i) GetMovie(i)->SetTickListenersEnabled(enable);
}

COggyMutex* COggyManager::GetMutex() {
    return &m_mutex;
}

const void* COggyManager::GetPlayerConfig() {
    if (m_initialized) return &m_player_config;
    return nullptr;
}

}  // namespace XG
