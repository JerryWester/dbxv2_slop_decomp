#pragma once
#include <cstdint>
#include "GE/Device.h"
#include "GE/Resource.h"
#include "XG/COggyTexture.h"
#include "XG/Monitor.h"
#include "XG/OggyManager.h"

struct Iggy;  // library movie handle, opaque

namespace XG {

struct OggyRect {
    OggyRect() = default;
    OggyRect(int x_, int y_, int width_, int height_) : x(x_), y(y_), width(width_), height(height_) {}

    int x;
    int y;
    int width;
    int height;
};

class OggyPlayer;

// GUESS: name. Called before the movie advances; may request a forced tick.
class IOggyTickListener {
public:
    virtual void OnTick(OggyPlayer* player, int* force_tick) = 0;
};

typedef void (*OggyDrawCallback)(void* player, void* payload);
typedef void (*OggyEventCallback)(void* event, OggyPlayer* player, void* context);
typedef void (*OggyDeleteCallback)(OggyPlayer* player);

// One playing movie (vtable 0x141105660; 45 slots, then the destructor).
// GUESS: method names. Game::Common::OggyUiPrefix is the clients' view of it.
class OggyPlayer {
public:
    virtual void Release() = 0;
    virtual void Advance() = 0;
    virtual void AdvanceTicks(unsigned int count) = 0;
    virtual void Display() = 0;
    virtual void Draw(void* context) = 0;
    virtual void DrawRegion(void* context, OggyDrawCallback callback, void* payload, void* region_a, void* region_b,
                            int unknown6, int unknown7, const OggyRect* clip) = 0;
    virtual void Lock() = 0;
    virtual void Unlock() = 0;
    virtual void FlushAll() = 0;
    virtual int GetMovieWidth() const = 0;
    virtual int GetMovieHeight() const = 0;
    virtual void SetStageSize(int width, int height) = 0;
    virtual int GetStageWidth() const = 0;
    virtual int GetStageHeight() const = 0;
    virtual void SetPosition(float x, float y) = 0;
    virtual float GetPositionX() const = 0;
    virtual float GetPositionY() const = 0;
    // The compiler reverses the order of overloads in the vtable: the four floats come first there.
    virtual void SetTransform(const float* matrix) = 0;
    virtual void SetTransform(float m00, float m01, float m10, float m11) = 0;
    virtual const float* GetTransform() const = 0;
    virtual void SetTextTranslate(int enable, int index) = 0;
    virtual int HasTextTranslate() const = 0;
    virtual int GetTextTranslate() const = 0;
    virtual void SetTextureSet(int enable, int index) = 0;
    virtual int HasTextureSet() const = 0;
    virtual int GetTextureSet() const = 0;
    virtual void BindSampler(GE::DeviceBase* device, unsigned int slot) = 0;
    virtual void SetTickListener0(IOggyTickListener* listener) = 0;
    virtual void SetTickListener1(IOggyTickListener* listener) = 0;
    virtual void SetTickListenersEnabled(int enable) = 0;
    virtual int GetTickListenersEnabled() const = 0;
    virtual void ResetFontCaching() = 0;
    virtual void SetFontCaching(int first, int second, int third, int fourth) = 0;
    virtual Iggy* GetHandle33() const = 0;
    virtual Iggy* GetHandle34() const = 0;
    virtual void SetEventCallback(OggyEventCallback callback, void* context) = 0;
    virtual std::uintptr_t Lookup(const char* name) = 0;
    virtual int Invoke(const char* name, void* result, int count, const void* arguments) = 0;
    virtual int InvokeMember(std::uintptr_t member, void* result, int count, const void* arguments) = 0;
    virtual void CollectGarbage() = 0;
    virtual void SetDeleteCallback(OggyDeleteCallback callback) = 0;
    virtual int HasViewport() const = 0;
    virtual void EnableViewport(int enable) = 0;
    virtual void GetViewport(int* x, int* y, int* width, int* height) const = 0;
    virtual void SetViewport(int x, int y, int width, int height) = 0;
    virtual ~OggyPlayer() {}
};

class COggyPlayer : public OggyPlayer {
public:
    COggyPlayer(COggyManager* manager, const void* movie, unsigned int movie_size, const void* textures,
                unsigned int textures_size, const void* names, unsigned int names_size);
    COggyPlayer(COggyManager* manager, const void* movie, unsigned int movie_size);

    void Release() override;
    void Advance() override;
    void AdvanceTicks(unsigned int count) override;
    void Display() override;
    void Draw(void* context) override;
    void DrawRegion(void* context, OggyDrawCallback callback, void* payload, void* region_a, void* region_b,
                    int unknown6, int unknown7, const OggyRect* clip) override;
    void Lock() override;
    void Unlock() override;
    void FlushAll() override;
    int GetMovieWidth() const override;
    int GetMovieHeight() const override;
    void SetStageSize(int width, int height) override;
    int GetStageWidth() const override;
    int GetStageHeight() const override;
    void SetPosition(float x, float y) override;
    float GetPositionX() const override;
    float GetPositionY() const override;
    void SetTransform(const float* matrix) override;
    void SetTransform(float m00, float m01, float m10, float m11) override;
    const float* GetTransform() const override;
    void SetTextTranslate(int enable, int index) override;
    int HasTextTranslate() const override;
    int GetTextTranslate() const override;
    void SetTextureSet(int enable, int index) override;
    int HasTextureSet() const override;
    int GetTextureSet() const override;
    void BindSampler(GE::DeviceBase* device, unsigned int slot) override;
    void SetTickListener0(IOggyTickListener* listener) override;
    void SetTickListener1(IOggyTickListener* listener) override;
    void SetTickListenersEnabled(int enable) override;
    int GetTickListenersEnabled() const override;
    void ResetFontCaching() override;
    void SetFontCaching(int first, int second, int third, int fourth) override;
    Iggy* GetHandle33() const override;
    Iggy* GetHandle34() const override;
    void SetEventCallback(OggyEventCallback callback, void* context) override;
    std::uintptr_t Lookup(const char* name) override;
    int Invoke(const char* name, void* result, int count, const void* arguments) override;
    int InvokeMember(std::uintptr_t member, void* result, int count, const void* arguments) override;
    void CollectGarbage() override;
    void SetDeleteCallback(OggyDeleteCallback callback) override;
    int HasViewport() const override;
    void EnableViewport(int enable) override;
    void GetViewport(int* x, int* y, int* width, int* height) const override;
    void SetViewport(int x, int y, int width, int height) override;
    virtual ~COggyPlayer();

    void OnEvent(void* event);      // 0x140794d40
    void RequestRelease();          // 0x140795300
    int IsReleasable() const;       // 0x1407952c0
    void CountDownDraw();           // 0x140795520
    int IsReleaseRequested() const; // 0x140795540

private:
    void Reset();
    void Open(const void* movie, unsigned int movie_size);
    void SetUp();
    void CreateSampler();
    void ApplyView();
    void NotifyTick(int* force_tick);
    void BeginCall();
    void EndCall();

    COggyManager* m_manager;             // +0x08
    Iggy* m_player;                      // +0x10
    int m_movie_width;                   // +0x18
    int m_movie_height;                  // +0x1c
    int m_stage_width;                   // +0x20
    int m_stage_height;                  // +0x24
    float m_x;                           // +0x28
    float m_y;                           // +0x2c
    float m_transform[4];                // +0x30
    float m_pending_ticks;               // +0x40
    IOggyTickListener* m_listeners[2];   // +0x48
    int m_listeners_enabled;             // +0x58
    COggyTexture m_texture;              // +0x60
    GE::Sampler* m_sampler;              // +0x90
    int m_text_translate;                // +0x98, -1 when unused
    int m_texture_set;                   // +0x9c, -1 when unused
    OggyEventCallback m_event_callback;  // +0xa0
    void* m_event_context;               // +0xa8
    int m_release_requested;             // +0xb0
    int m_draw_countdown;                // +0xb4
    Monitor m_monitor;                   // +0xb8
    OggyDeleteCallback m_delete_callback;  // +0xe0
    bool m_has_viewport;                 // +0xe8
    OggyRect m_viewport;                 // +0xec
    float m_gc_ticks;                    // +0xfc
};
static_assert(sizeof(COggyPlayer) == 0x100, "COggyPlayer size");

}  // namespace XG
