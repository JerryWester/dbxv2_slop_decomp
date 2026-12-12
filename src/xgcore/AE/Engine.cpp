#include "AE/Engine.h"
#include "Afx/IFramework.h"
#include "XG/Heap.h"
#include "XG/Thread.h"
#include <algorithm>
#include <float.h>
#include <math.h>
#include <mmsystem.h>
#include <ks.h>
#include <ksmedia.h>
#include <string.h>

namespace XG {
namespace AE {

HRESULT XAudio2Create(IXAudio2** out);

// Stands in for IXAudio2 and recreates the device objects after a device loss.
// Only the parts the engine uses are declared; its code starts at 0x1800be6c0.
class XAudio2Proxy : public IXAudio2 {
public:
    enum State {
        kState_Ready = 1,
        kState_Reset = 2,  // recreate on the next Update
    };
    struct MasteringVoice {
        void* vtable;
        IXAudio2MasteringVoice* voice;  // 0x08
    };

    explicit XAudio2Proxy(IXAudio2* device);
    void Update();

    HRESULT __stdcall QueryInterface(REFIID iid, void** out) override;
    ULONG __stdcall AddRef() override;
    ULONG __stdcall Release() override;
    HRESULT __stdcall GetDeviceCount(UINT32* count) override;
    HRESULT __stdcall GetDeviceDetails(UINT32 index, XAudio2DeviceDetails* details) override;
    HRESULT __stdcall Initialize(UINT32 flags, UINT32 processor) override;
    HRESULT __stdcall RegisterForCallbacks(IXAudio2EngineCallback* callback) override;
    void __stdcall UnregisterForCallbacks(IXAudio2EngineCallback* callback) override;
    HRESULT __stdcall CreateSourceVoice(IXAudio2SourceVoice** voice, const WAVEFORMATEX* format, UINT32 flags,
                                        float max_frequency_ratio, IXAudio2VoiceCallback* callback,
                                        const XAudio2VoiceSends* sends, const XAudio2EffectChain* chain) override;
    HRESULT __stdcall CreateSubmixVoice(IXAudio2SubmixVoice** voice, UINT32 channels, UINT32 sample_rate,
                                        UINT32 flags, UINT32 stage, const XAudio2VoiceSends* sends,
                                        const XAudio2EffectChain* chain) override;
    HRESULT __stdcall CreateMasteringVoice(IXAudio2MasteringVoice** voice, UINT32 channels, UINT32 sample_rate,
                                           UINT32 flags, UINT32 device_index,
                                           const XAudio2EffectChain* chain) override;
    HRESULT __stdcall StartEngine() override;
    void __stdcall StopEngine() override;
    HRESULT __stdcall CommitChanges(UINT32 op_set) override;
    void __stdcall GetPerformanceData(XAudio2PerformanceData* data) override;
    void __stdcall SetDebugConfiguration(const XAudio2DebugConfiguration* config, void* reserved) override;

    void Reset() { m_state = kState_Reset; }
    IXAudio2MasteringVoice* GetMasteringVoice() const { return m_mastering ? m_mastering->voice : nullptr; }
    bool IsMuted() const {
        if (IXAudio2MasteringVoice* voice = GetMasteringVoice()) {
            float volume;
            voice->GetVolume(&volume);
            if (volume == 0.0f) return true;
        }
        return false;
    }

private:
    int m_state;                  // 0x08
    IXAudio2* m_device;           // 0x10
    void* m_source;               // 0x18
    MasteringVoice* m_mastering;  // 0x20
    unsigned char m_unk28[0x60];  // 0x28
};
static_assert(sizeof(XAudio2Proxy) == 0x88, "XAudio2Proxy size");

class Engine : public IEngine {
public:
    Engine();
    virtual ~Engine();
    ErrorCode Initialize(const EngineDesc& desc) override;
    void Finalize() override;
    ErrorCode Sync() override;
    ErrorCode CreateStream(IStream*& stream, StreamCallback callback, void* arg) override;
    void ReleaseStream(IStream* stream) override;
    void SetOutputChannels(int channels) override;
    int GetOutputChannels() override;
    const StreamFormat* GetFormat() const override;
    void GetStreams(std::vector<IStream*>& streams) override;
    void ResetDevice() override;

    XAudio2Proxy* GetXAudio2() const { return m_xaudio2; }
    IXAudio2MasteringVoice* GetMasteringVoice() const { return m_mastering; }

private:
    XAudio2Proxy* m_xaudio2;              // 0x08
    IXAudio2MasteringVoice* m_mastering;  // 0x10
    StreamFormat m_format;                // 0x18
    std::vector<IStream*> m_streams;      // 0x28  all of them are Stream objects
    HMODULE m_module;                     // 0x40
};
static_assert(sizeof(Engine) == 0x48, "Engine size");

class Stream : public IStream {
public:
    Stream(Engine* engine, StreamCallback callback, void* arg);
    virtual ~Stream();
    ErrorCode Initialize() override;
    void Finalize() override;
    void Start() override;
    void Stop() override;
    void SetVolumeLevel(float level) override;
    float GetVolumeLevel() override;

    void SetOutputChannels(int channels);

private:
    enum {
        kChannels = 6,
        kOutputChannels = 2,
        kSamples = 0x200,
        kBuffers = 4,
    };

    void Update();
    unsigned int ThreadMain(void* arg);

    Engine* m_engine;                              // 0x08
    StreamCallback m_callback;                     // 0x10
    void* m_arg;                                   // 0x18
    CRITICAL_SECTION m_cs;                         // 0x20
    void* m_thread;                                // 0x48
    int m_stop;                                    // 0x50
    float m_matrix[kChannels * kOutputChannels];   // 0x54  output matrix
    float m_input[kChannels][kSamples];            // 0x84  planar, from the callback
    float m_output[kBuffers][kSamples * kChannels];  // 0x3084  interleaved, queued on the voice
    int m_index;                                   // 0xf084  next output buffer
    IXAudio2SourceVoice* m_voice;                  // 0xf088
};
static_assert(sizeof(Stream) == 0xf090, "Stream size");

namespace {

Engine* s_engine = nullptr;

class ScopedCS {
public:
    explicit ScopedCS(CRITICAL_SECTION& cs) : m_cs(&cs) { EnterCriticalSection(m_cs); }
    ~ScopedCS() { LeaveCriticalSection(m_cs); }

private:
    CRITICAL_SECTION* m_cs;
};

}  // namespace

IEngine* GetEngine() { return s_engine; }

ErrorCode Initialize(const EngineDesc& desc) {
    Engine* engine = XG_NEW Engine();
    if (engine) {
        if (engine->Initialize(desc) != kErrorCode_Success) {
            delete engine;
            return kErrorCode_Success;
        }
        s_engine = engine;
        return kErrorCode_Success;
    }
    return kErrorCode_Failed;
}

void Finalize() {
    if (s_engine) {
        s_engine->Finalize();
        if (s_engine) delete s_engine;
        s_engine = nullptr;
    }
}

ErrorCode Sync() {
    if (s_engine) s_engine->Sync();
    return kErrorCode_Success;
}

EngineStatus GetStatus() { return s_engine ? kEngineStatus_Running : kEngineStatus_Stopped; }

ErrorCode CreateStream(IStream*& stream, StreamCallback callback, void* arg) {
    if (!s_engine) return kErrorCode_Success;
    return s_engine->CreateStream(stream, callback, arg);
}

void ReleaseStream(IStream* stream) {
    if (s_engine) s_engine->ReleaseStream(stream);
}

int GetOutputChannels() {
    if (!s_engine) return 0;
    return s_engine->GetOutputChannels();
}

void SetVolumeLevel(IStream* stream, float level) {
    if (stream) stream->SetVolumeLevel(level);
}

float GetVolumeLevel(IStream* stream) {
    if (!stream) return 0.0f;
    return stream->GetVolumeLevel();
}

float DecibelsToAmpRatio(float decibels) { return powf(10.0f, decibels * 0.05f); }

float AmpRatioToDecibels(float ratio) {
    if (ratio == 0.0f) return -FLT_MAX;
    return log10f(ratio) * 20.0f;
}

IXAudio2* GetXAudio2() { return s_engine ? s_engine->GetXAudio2() : nullptr; }

IXAudio2MasteringVoice* GetXAudio2MasteringVoice() { return s_engine ? s_engine->GetMasteringVoice() : nullptr; }

inline Engine::Engine() : m_xaudio2(nullptr), m_mastering(nullptr), m_module(nullptr) {
    m_module = LoadLibraryExW(L"XAudio2_7.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
}

inline Engine::~Engine() {
    if (m_module) FreeLibrary(m_module);
}

ErrorCode Engine::Initialize(const EngineDesc&) {
    m_format.channels = 6;
    m_format.bits = 32;
    m_format.sample_rate = 48000;
    m_format.output_channels = 0;
    if (XAudio2Create(reinterpret_cast<IXAudio2**>(&m_xaudio2)) < 0) return kErrorCode_Error;
    m_xaudio2 = new (nullptr, 0, nullptr) XAudio2Proxy(m_xaudio2);

    UINT32 count = 0;
    m_xaudio2->GetDeviceCount(&count);
    if (count > 0) {
        if (m_xaudio2->CreateMasteringVoice(&m_mastering, 0, 48000, 0, 0, nullptr) < 0) return kErrorCode_Error;
    }
    timeEndPeriod(1);
    timeBeginPeriod(1);
    SetOutputChannels(m_format.output_channels);
    return kErrorCode_Success;
}

void Engine::Finalize() {
    while (!m_streams.empty()) {
        ReleaseStream(m_streams.front());
    }
    m_streams.clear();
    if (m_mastering) {
        m_mastering->DestroyVoice();
        m_mastering = nullptr;
    }
    if (m_xaudio2) {
        m_xaudio2->StopEngine();
        m_xaudio2->Release();
        m_xaudio2 = nullptr;
    }
}

void Engine::ResetDevice() {
    if (m_xaudio2) m_xaudio2->Reset();
}

// Runs device recovery and mutes the master volume while the app is inactive.
ErrorCode Engine::Sync() {
    m_xaudio2->Update();

    bool muted = m_xaudio2->IsMuted();
    int active = Afx::IFramework::GetInstance()->vf52();
    if (!muted) {
        if (!active) {
            if (IXAudio2MasteringVoice* voice = m_xaudio2->GetMasteringVoice()) voice->SetVolume(0.0f);
        }
    } else if (active) {
        if (IXAudio2MasteringVoice* voice = m_xaudio2->GetMasteringVoice()) voice->SetVolume(1.0f);
    }
    return kErrorCode_Success;
}

ErrorCode Engine::CreateStream(IStream*& stream, StreamCallback callback, void* arg) {
    IStream* result = XG_NEW Stream(this, callback, arg);
    if (!result) return kErrorCode_Failed;
    m_streams.push_back(result);
    result->Initialize();
    result->Start();
    stream = result;
    return kErrorCode_Success;
}

void Engine::ReleaseStream(IStream* stream) {
    std::vector<IStream*>::iterator it = std::find(m_streams.begin(), m_streams.end(), stream);
    if (it != m_streams.end()) {
        IStream* found = *it;
        if (found) {
            found->Stop();
            found->Finalize();
            delete found;
        }
        m_streams.erase(it);
    }
}

void Engine::SetOutputChannels(int channels) {
    if (channels == 0) channels = GetOutputChannels() == 2 ? 2 : 1;
    m_format.output_channels = channels;
    for (IStream* stream : m_streams) {
        static_cast<Stream*>(stream)->SetOutputChannels(channels);
    }
}

static inline DWORD GetSpeakerMask(IXAudio2* xaudio2) {
    XAudio2DeviceDetails details;
    DWORD mask = 0;
    xaudio2->GetDeviceDetails(0, &details);
    if (details.role & 8) mask = details.output_format.dwChannelMask;
    return mask;
}

// Channel count of the default game device's speaker setup.
int Engine::GetOutputChannels() {
    if (!m_xaudio2) return 0;
    DWORD mask = GetSpeakerMask(m_xaudio2);
    switch (mask) {
    case KSAUDIO_SPEAKER_7POINT1:
    case KSAUDIO_SPEAKER_7POINT1_SURROUND:
        return 8;
    case KSAUDIO_SPEAKER_5POINT1:
    case KSAUDIO_SPEAKER_5POINT1_SURROUND:
        return 6;
    case 0x3b:  // 4.1
        return 5;
    case KSAUDIO_SPEAKER_QUAD:
    case KSAUDIO_SPEAKER_SURROUND:
        return 4;
    case KSAUDIO_SPEAKER_2POINT1:
        return 3;
    case KSAUDIO_SPEAKER_MONO:
        return 1;
    case KSAUDIO_SPEAKER_STEREO:
        return 2;
    }
    return 0;
}

const StreamFormat* Engine::GetFormat() const { return &m_format; }

void Engine::GetStreams(std::vector<IStream*>& streams) {
    streams.clear();
    streams = m_streams;
}

HRESULT XAudio2Create(IXAudio2** out) {
    static const GUID kClsid = {0x5a508685, 0xa254, 0x4fba, {0x9b, 0x82, 0x9a, 0x24, 0xb0, 0x03, 0x06, 0xaf}};
    static const GUID kIid = {0x8bcf1f58, 0x9fe7, 0x4583, {0x8a, 0xc6, 0xe2, 0xad, 0xc4, 0x65, 0xc8, 0xbb}};
    IXAudio2* device;
    HRESULT hr = CoCreateInstance(kClsid, nullptr, CLSCTX_INPROC_SERVER, kIid, reinterpret_cast<void**>(&device));
    if (SUCCEEDED(hr)) {
        hr = device->Initialize();
        if (SUCCEEDED(hr)) {
            *out = device;
        } else {
            device->Release();
        }
    }
    return hr;
}

inline Stream::Stream(Engine* engine, StreamCallback callback, void* arg)
    : m_engine(engine), m_callback(callback), m_arg(arg) {
    InitializeCriticalSectionAndSpinCount(&m_cs, 0);
    m_thread = nullptr;
    m_stop = 0;
    m_index = 0;
    m_voice = nullptr;
}

inline Stream::~Stream() { DeleteCriticalSection(&m_cs); }

ErrorCode Stream::Initialize() {
    Engine* engine = m_engine;
    const StreamFormat* format = engine->GetFormat();
    IXAudio2* xaudio2 = engine->GetXAudio2();
    if (!engine->GetMasteringVoice()) return kErrorCode_NotFound;

    WAVEFORMATEXTENSIBLE wave = {WAVE_FORMAT_EXTENSIBLE};
    wave.Format.nChannels = static_cast<WORD>(format->channels);
    wave.Format.wBitsPerSample = static_cast<WORD>(format->bits);
    wave.Format.nSamplesPerSec = format->sample_rate;
    wave.Format.nBlockAlign = wave.Format.nChannels * (wave.Format.wBitsPerSample / 8);
    wave.Format.nAvgBytesPerSec = wave.Format.nBlockAlign * wave.Format.nSamplesPerSec;
    wave.Format.cbSize = sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX);
    wave.Samples.wValidBitsPerSample = wave.Format.wBitsPerSample;
    wave.SubFormat = KSDATAFORMAT_SUBTYPE_IEEE_FLOAT;
    wave.dwChannelMask = format->channels != 6 ? KSAUDIO_SPEAKER_STEREO : KSAUDIO_SPEAKER_5POINT1;
    if (xaudio2->CreateSourceVoice(&m_voice, &wave.Format) < 0) return kErrorCode_Error;

    SetOutputChannels(format->output_channels);
    m_voice->Start(0);

    ThreadDesc desc;
    desc.name = "AE Stream";
    desc.stack_size = 0;
    desc.unk0c = 0;
    desc.priority = kThreadPriority_Highest;
    desc.affinity = 0;
    return ThreadCreate(desc, core_thread_main, XG_NEW ThreadFunctor<Stream>(this, &Stream::ThreadMain, nullptr),
                        m_thread);
}

void Stream::Finalize() {
    if (m_thread) {
        m_stop = 1;
        ThreadWait(m_thread);
        ThreadRelease(m_thread);
        m_thread = nullptr;
    }
    if (m_voice) {
        m_voice->DestroyVoice();
        m_voice = nullptr;
    }
}

void Stream::Start() {}

void Stream::Stop() {}

void Stream::SetVolumeLevel(float level) {
    if (m_voice) m_voice->SetVolume(level);
}

float Stream::GetVolumeLevel() {
    float level = 0.0f;
    if (m_voice) m_voice->GetVolume(&level);
    return level;
}

void Stream::SetOutputChannels(int channels) {
    switch (channels) {
    case 1:
        for (unsigned int i = 0; i < kChannels * kOutputChannels; ++i) m_matrix[i] = 1.0f;
        break;
    case 2: {
        // left = L + (C + LFE + SL) * 0.707, right = R + (C + LFE + SR) * 0.707
        m_matrix[0] = 1.0f;
        m_matrix[1] = 0.0f;
        m_matrix[2] = 0.70710677f;
        m_matrix[3] = 0.0f;
        m_matrix[4] = 0.70710677f;
        m_matrix[5] = 0.0f;
        m_matrix[6] = 0.0f;
        m_matrix[7] = 1.0f;
        m_matrix[8] = 0.70710677f;
        m_matrix[9] = 0.0f;
        m_matrix[10] = 0.0f;
        m_matrix[11] = 0.70710677f;
        break;
    }
    }
    m_voice->SetOutputMatrix(nullptr, kChannels, kOutputChannels, m_matrix);
}

// Refills the voice's queue from the callback. noinline: as in the original.
__declspec(noinline) void Stream::Update() {
    ScopedCS lock(m_cs);
    XAudio2VoiceState state;
    m_voice->GetState(&state);
    for (unsigned int n = state.buffers_queued; n < kBuffers; ++n) {
        float* output = m_output[m_index];
        unsigned int samples;
        if (m_callback) {
            float* channels[kChannels];
            for (int i = 0; i < kChannels; ++i) channels[i] = m_input[i];
            samples = m_callback(kChannels, channels, kSamples, m_arg);
            for (unsigned int i = 0; i < samples; ++i) {
                for (unsigned int c = 0; c < kChannels; ++c) {
                    output[i * kChannels + c] = channels[c][i];
                }
            }
        } else {
            samples = kSamples;
            memset(output, 0, sizeof(m_output[0]));
        }
        if (samples) {
            XAudio2Buffer buffer = {};
            buffer.audio_bytes = samples * kChannels * sizeof(float);
            buffer.audio_data = reinterpret_cast<const BYTE*>(output);
            m_voice->SubmitSourceBuffer(&buffer);
        }
        ++m_index;
        if (m_index >= kBuffers) m_index = 0;
    }
}

unsigned int Stream::ThreadMain(void*) {
    while (!m_stop) {
        Update();
        Sleep(10);
    }
    return 0;
}

}  // namespace AE
}  // namespace XG
