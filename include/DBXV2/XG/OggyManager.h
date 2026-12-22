#pragma once
#include "XG/COggyAllocator.h"
#include "XG/COggyMutex.h"
#include "XG/COggyTextTranslate.h"
#include "XG/COggyTextureSubstitution.h"

struct Iggy;
struct OggyExternalCall;

namespace XG {
namespace Eva { class EmDrawContext; }
namespace GE { class DeviceWin32Dx11; }
namespace Game { namespace Common { struct OggyUiPrefix; }}

typedef OggyTextureSubstitution OggyTextureSet;
typedef OggyTextTranslate OggyManagerSlot12Object;

class COggyLibrary;
class COggyPlayer;
class OggyLibrary;
class OggyPlayer;
struct OggyRect;

// Sees every script event before the movie it belongs to; nonzero consumes it.
typedef int (*OggyEventHook)(void* event, Iggy* player, void* context);

// Owns the running movies and the state of the movie library (vtable
// 0x141105170, 43 slots, then the destructor). GUESS: method names.
class OggyManager {
public:
    virtual void Initialize(unsigned int capacity) = 0;
    virtual int IsInitialized() const = 0;
    virtual void Finalize() = 0;
    virtual void vf03() = 0;
    virtual void Update() = 0;
    virtual void SetOwnerThread(unsigned int thread_id) = 0;
    virtual void InstallFont(const void* data, int index, const char* name, int bold, int italic) = 0;
    virtual void SetIndirectFont(const char* name, int bold, int italic, const char* target, int target_bold,
                                 int target_italic) = 0;
    virtual void SetEventHook(OggyEventHook hook, void* context) = 0;
    virtual void SetTextTranslateCount(unsigned int count) = 0;
    virtual unsigned int GetTextTranslateCount() const = 0;
    virtual const OggyTextTranslate* GetConstTextTranslate(unsigned int index) const = 0;
    virtual OggyTextTranslate* vf12(int index) = 0;  // +0x60
    virtual void ResetTextTranslates() = 0;
    virtual void SetTextureSetCount(unsigned int count) = 0;
    virtual unsigned int GetTextureSetCount() const = 0;
    virtual const OggyTextureSubstitution* GetConstTextureSet(unsigned int index) const = 0;
    virtual OggyTextureSubstitution* GetTextureSet(int index) = 0;  // +0x88
    virtual void ResetTextureSets() = 0;
    virtual OggyPlayer* CreateMovieFromData(const void* movie, unsigned int movie_size) = 0;
    virtual OggyPlayer* CreateMovieWithSelection(const void* movie, unsigned int movie_size,
                                                 unsigned int text_translate, unsigned int texture_set) = 0;
    virtual Game::Common::OggyUiPrefix* CreateMovie(const void* movie, unsigned int movie_size,
                                                   const void* textures, unsigned int texture_size) = 0;  // +0xa8
    virtual OggyPlayer* CreateMovieWithSets(const void* movie, unsigned int movie_size, const void* textures,
                                            unsigned int texture_size, unsigned int text_translate,
                                            unsigned int texture_set) = 0;
    virtual OggyPlayer* CreateNamedMovie(const void* movie, unsigned int movie_size, const void* textures,
                                         unsigned int texture_size, const void* names, unsigned int names_size) = 0;
    virtual OggyPlayer* CreateNamedMovieWithSets(const void* movie, unsigned int movie_size, const void* textures,
                                                 unsigned int texture_size, const void* names,
                                                 unsigned int names_size, unsigned int text_translate,
                                                 unsigned int texture_set) = 0;
    virtual void ReleaseMovie(Game::Common::OggyUiPrefix* movie) = 0;  // +0xc8
    virtual unsigned int GetMovieCount() const = 0;
    virtual const OggyPlayer* GetConstMovie(unsigned int index) const = 0;
    virtual OggyPlayer* GetMovie(unsigned int index) = 0;
    virtual OggyLibrary* CreateLibrary(const void* name, const void* movie, unsigned int movie_size) = 0;
    virtual OggyLibrary* CreateTexturedLibrary(const void* name, const void* movie, unsigned int movie_size,
                                               const void* textures, unsigned int texture_size) = 0;
    virtual OggyLibrary* CreateNamedLibrary(const void* name, const void* movie, unsigned int movie_size,
                                            const void* textures, unsigned int texture_size, const void* names,
                                            unsigned int names_size) = 0;
    virtual void ReleaseLibrary(OggyLibrary* library) = 0;
    virtual unsigned int GetLibraryCount() const = 0;
    virtual const OggyLibrary* GetConstLibrary(unsigned int index) const = 0;
    virtual OggyLibrary* GetLibrary(unsigned int index) = 0;
    virtual void BeginDraw(GE::DeviceWin32Dx11* device) = 0;
    virtual void SetDevice(GE::DeviceWin32Dx11* device) = 0;
    virtual void QueueSync(Eva::EmDrawContext* context) = 0;
    virtual void OnLostDevice() = 0;
    virtual int OnResetDevice() = 0;
    virtual void CollectGarbage() = 0;
    virtual void SetTickListenersEnabled(int enable) = 0;
    virtual ~OggyManager() {}
};

// What the library is given for every new movie. GUESS: member names; the
// values past the allocator are only known from Initialize.
struct OggyPlayerConfig {
    OggyAllocatorCallbacks allocator;  // +0x00
    int unknown18;
    int unknown1c;
    int unknown20;
    int unknown24;
    int unknown28;
    int unknown2c;
    int unknown30;
    int unknown34;
    void* unknown38;
    void* unknown40;
    int unknown48;
    int unknown4c;
    int unknown50;
    int unknown54;
    float unknown58;
    float unknown5c;
};
static_assert(sizeof(OggyPlayerConfig) == 0x60, "OggyPlayerConfig size");

class COggyManager : public OggyManager {
public:
    COggyManager();
    void Initialize(unsigned int capacity) override;
    int IsInitialized() const override;
    void Finalize() override;
    void vf03() override;
    void Update() override;
    void SetOwnerThread(unsigned int thread_id) override;
    void InstallFont(const void* data, int index, const char* name, int bold, int italic) override;
    void SetIndirectFont(const char* name, int bold, int italic, const char* target, int target_bold,
                         int target_italic) override;
    void SetEventHook(OggyEventHook hook, void* context) override;
    void SetTextTranslateCount(unsigned int count) override;
    unsigned int GetTextTranslateCount() const override;
    const OggyTextTranslate* GetConstTextTranslate(unsigned int index) const override;
    OggyTextTranslate* vf12(int index) override;
    void ResetTextTranslates() override;
    void SetTextureSetCount(unsigned int count) override;
    unsigned int GetTextureSetCount() const override;
    const OggyTextureSubstitution* GetConstTextureSet(unsigned int index) const override;
    OggyTextureSubstitution* GetTextureSet(int index) override;
    void ResetTextureSets() override;
    OggyPlayer* CreateMovieFromData(const void* movie, unsigned int movie_size) override;
    OggyPlayer* CreateMovieWithSelection(const void* movie, unsigned int movie_size, unsigned int text_translate,
                                         unsigned int texture_set) override;
    Game::Common::OggyUiPrefix* CreateMovie(const void* movie, unsigned int movie_size, const void* textures,
                                            unsigned int texture_size) override;
    OggyPlayer* CreateMovieWithSets(const void* movie, unsigned int movie_size, const void* textures,
                                    unsigned int texture_size, unsigned int text_translate,
                                    unsigned int texture_set) override;
    OggyPlayer* CreateNamedMovie(const void* movie, unsigned int movie_size, const void* textures,
                                 unsigned int texture_size, const void* names, unsigned int names_size) override;
    OggyPlayer* CreateNamedMovieWithSets(const void* movie, unsigned int movie_size, const void* textures,
                                         unsigned int texture_size, const void* names, unsigned int names_size,
                                         unsigned int text_translate, unsigned int texture_set) override;
    void ReleaseMovie(Game::Common::OggyUiPrefix* movie) override;
    unsigned int GetMovieCount() const override;
    const OggyPlayer* GetConstMovie(unsigned int index) const override;
    OggyPlayer* GetMovie(unsigned int index) override;
    OggyLibrary* CreateLibrary(const void* name, const void* movie, unsigned int movie_size) override;
    OggyLibrary* CreateTexturedLibrary(const void* name, const void* movie, unsigned int movie_size,
                                       const void* textures, unsigned int texture_size) override;
    OggyLibrary* CreateNamedLibrary(const void* name, const void* movie, unsigned int movie_size,
                                    const void* textures, unsigned int texture_size, const void* names,
                                    unsigned int names_size) override;
    void ReleaseLibrary(OggyLibrary* library) override;
    unsigned int GetLibraryCount() const override;
    const OggyLibrary* GetConstLibrary(unsigned int index) const override;
    OggyLibrary* GetLibrary(unsigned int index) override;
    void BeginDraw(GE::DeviceWin32Dx11* device) override;
    void SetDevice(GE::DeviceWin32Dx11* device) override;
    void QueueSync(Eva::EmDrawContext* context) override;
    void OnLostDevice() override;
    int OnResetDevice() override;
    void CollectGarbage() override;
    void SetTickListenersEnabled(int enable) override;
    virtual ~COggyManager();

    COggyMutex* GetMutex();  // 0x140793b80
    // GUESS: names, from the calls COggyPlayer makes.
    const void* GetPlayerConfig();            // 0x140793b60
    void SelectTextTranslate(int index);      // 0x1407940b0
    void ClearTextTranslate();                // 0x140792bb0
    void SelectTextureSet(int index);         // 0x1407941b0
    void ClearTextureSet();                   // 0x140792bd0
    void QueueDraw(void* context, COggyPlayer* player, void (*callback)(void* player, void* payload), void* payload,
                   void* region_a, void* region_b, int unknown6, int unknown7, const OggyRect* clip);  // 0x140793490

private:
    static int ExternalAS3Callback(void* manager, Iggy* player, OggyExternalCall* call);  // 0x140793bc0
    static unsigned int DrawCommand(const unsigned __int64* command);  // 0x1407938e0
    static unsigned int SyncCommand(const unsigned __int64* command);  // 0x140793b30
    static int IsOwnerThread(void* manager);                           // 0x140793f60

    int m_initialized;                    // +0x08
    unsigned int m_owner_thread;          // +0x0c
    OggyEventHook m_event_hook;           // +0x10
    void* m_event_hook_context;           // +0x18
    unsigned int m_text_translate_count;  // +0x20
    COggyTextTranslate* m_text_translates;  // +0x28
    unsigned int m_texture_set_count;     // +0x30
    COggyTextureSubstitution* m_texture_sets;  // +0x38
    COggyPlayer** m_movies;               // +0x40
    unsigned int m_movie_capacity;        // +0x48
    unsigned int m_movie_count;           // +0x4c
    COggyLibrary** m_libraries;           // +0x50
    unsigned int m_library_capacity;      // +0x58
    unsigned int m_library_count;         // +0x5c
    COggyAllocator* m_allocator;          // +0x60
    OggyPlayerConfig m_player_config;     // +0x68
    float m_unknownc8;                    // +0xc8
    unsigned int m_draw_command;          // +0xcc
    unsigned int m_sync_command;          // +0xd0
    COggyMutex m_mutex;                   // +0xd8
    int m_drawing;                        // +0x108, a movie was drawn this frame
};
static_assert(sizeof(COggyManager) == 0x110, "COggyManager size");

int sub_140790760();           // GUESS: nonzero while the manager exists
OggyManager* sub_140790710();  // GUESS: the current manager
}  // namespace XG
