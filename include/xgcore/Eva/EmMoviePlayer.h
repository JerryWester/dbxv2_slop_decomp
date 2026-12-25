#pragma once
#include "Eva/IEmMovie.h"
#include <string.h>

struct IGraphBuilder;
struct IMediaControl;
struct IMediaSeeking;
struct IBasicAudio;
struct IBaseFilter;
struct IPin;

namespace XG {
namespace Eva {

class EmMovieRenderer;

// Used part of the textures (GUESS). Its constructor runs before the memset of
// the owner.
struct EmMovieUv {
    EmMovieUv() : x(0.0f), y(0.0f), z(0.0f), w(0.0f) {}

    float x, y, z, w;
};

// Format of the pictures that the renderer writes.
struct EmMoviePicture {
    int format;           // 0x00  0: one BGRA texture, 1: YV12 in three textures
    unsigned int width;   // 0x04
    unsigned int height;  // 0x08
    int pitch;            // 0x0c  bytes of a source line
    unsigned int unk10;   // 0x10  width again
    unsigned int unk14;   // 0x14  height again
    EmMovieUv uv;         // 0x18
};

struct EmMovieInfo {
    EmMovieInfo() { memset(this, 0, sizeof(*this)); }

    unsigned char unk000[0x100];  // 0x000
    EmMoviePicture picture;       // 0x100
    unsigned char unk128[0x10];   // 0x128
    double time;                  // 0x138  seconds
    double duration;              // 0x140  seconds
    unsigned char unk148[0x10];   // 0x148
};

// DirectShow movie player of the PC version. The class name is a guess: the
// DLL has no RTTI for it (vtable 0x180352f40).
class EmMoviePlayer : public IEmMovie {
public:
    EmMoviePlayer() {
        m_graph = nullptr;
        m_control = nullptr;
        m_seeking = nullptr;
        m_audio = nullptr;
        m_source = nullptr;
        m_renderer = nullptr;
        m_loop = 0;
        m_initialized = 0;
    }
    virtual ~EmMoviePlayer() {}
    virtual int Initialize() override;
    virtual void Finalize() override;
    virtual ErrorCode Create(const EmMovieCreateParameter& param) override;
    virtual void Destroy() override;
    virtual void Play() override;
    virtual void Stop() override;
    virtual void Pause(int pause) override;
    virtual int IsPaused() override;
    virtual void Update() override;
    virtual void Seek(double seconds) override;
    virtual int IsEnd() override;
    virtual void SetVolume(float volume) override;
    virtual const EmMovieInfo* GetInfo() override;
    virtual EmMovieTexture* GetTexture(int index) override;
    virtual int IsInitialized() override;

private:
    IPin* FindPin(IBaseFilter* filter, int direction);  // 0: input, 1: output

    IGraphBuilder* m_graph;       // 0x008
    IMediaControl* m_control;     // 0x010
    IMediaSeeking* m_seeking;     // 0x018
    IBasicAudio* m_audio;         // 0x020
    IBaseFilter* m_source;        // 0x028
    EmMovieRenderer* m_renderer;  // 0x030  owned by the graph
    EmMovieInfo m_info;           // 0x038
    int m_loop;                   // 0x190
    int m_initialized;            // 0x194
};
static_assert(sizeof(EmMovieInfo) == 0x158, "EmMovieInfo size");
static_assert(sizeof(EmMoviePlayer) == 0x198, "EmMoviePlayer size");

}  // namespace Eva
}  // namespace XG
