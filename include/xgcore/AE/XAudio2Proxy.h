#pragma once
// Stand-ins for the XAudio2 objects the engine hands out. The device proxy
// remembers how the voices were created, so that it can release everything
// after a critical error and rebuild it later. While the device is not ready,
// most forwarded calls do nothing and return S_FALSE.
#include "AE/XAudio27.h"

namespace XG {
namespace AE {

class XAudio2Proxy;

HRESULT XAudio2Create(IXAudio2** out);  // AE/Engine.cpp

// Flags the device for recovery when XAudio2 reports a critical error.
class XAudio2EngineCallback : public IXAudio2EngineCallback {
public:
    explicit XAudio2EngineCallback(XAudio2Proxy* proxy) : m_proxy(proxy) {}

    void __stdcall OnProcessingPassStart() override;
    void __stdcall OnProcessingPassEnd() override;
    void __stdcall OnCriticalError(HRESULT error) override;

private:
    XAudio2Proxy* m_proxy;  // 0x08
};
static_assert(sizeof(XAudio2EngineCallback) == 0x10, "XAudio2EngineCallback size");

// Only GetVoiceDetails and DestroyVoice are forwarded.
class XAudio2MasteringVoiceProxy : public IXAudio2MasteringVoice {
public:
    XAudio2MasteringVoiceProxy(IXAudio2MasteringVoice* voice, XAudio2Proxy* proxy) : m_voice(voice), m_proxy(proxy) {}

    void __stdcall GetVoiceDetails(XAudio2VoiceDetails* details) override;
    HRESULT __stdcall SetOutputVoices(const XAudio2VoiceSends* sends) override;
    HRESULT __stdcall SetEffectChain(const XAudio2EffectChain* chain) override;
    HRESULT __stdcall EnableEffect(UINT32 index, UINT32 op_set) override;
    HRESULT __stdcall DisableEffect(UINT32 index, UINT32 op_set) override;
    void __stdcall GetEffectState(UINT32 index, BOOL* enabled) override;
    HRESULT __stdcall SetEffectParameters(UINT32 index, const void* p, UINT32 size, UINT32 op_set) override;
    HRESULT __stdcall GetEffectParameters(UINT32 index, void* p, UINT32 size) override;
    HRESULT __stdcall SetFilterParameters(const XAudio2FilterParameters* p, UINT32 op_set) override;
    void __stdcall GetFilterParameters(XAudio2FilterParameters* p) override;
    HRESULT __stdcall SetOutputFilterParameters(IXAudio2Voice* dest, const XAudio2FilterParameters* p,
                                                UINT32 op_set) override;
    void __stdcall GetOutputFilterParameters(IXAudio2Voice* dest, XAudio2FilterParameters* p) override;
    HRESULT __stdcall SetVolume(float volume, UINT32 op_set) override;
    void __stdcall GetVolume(float* volume) override;
    HRESULT __stdcall SetChannelVolumes(UINT32 channels, const float* volumes, UINT32 op_set) override;
    void __stdcall GetChannelVolumes(UINT32 channels, float* volumes) override;
    HRESULT __stdcall SetOutputMatrix(IXAudio2Voice* dest, UINT32 source_channels, UINT32 dest_channels,
                                      const float* matrix, UINT32 op_set) override;
    void __stdcall GetOutputMatrix(IXAudio2Voice* dest, UINT32 source_channels, UINT32 dest_channels,
                                   float* matrix) override;
    void __stdcall DestroyVoice() override;

    IXAudio2MasteringVoice* m_voice;  // 0x08  null while the device is lost

private:
    XAudio2Proxy* m_proxy;  // 0x10
};
static_assert(sizeof(XAudio2MasteringVoiceProxy) == 0x18, "XAudio2MasteringVoiceProxy size");

// Forwards the output matrix, queue, state and pitch calls. SetVolume and
// GetVolume do nothing, so a stream's volume level has no effect.
class XAudio2SourceVoiceProxy : public IXAudio2SourceVoice {
public:
    XAudio2SourceVoiceProxy(IXAudio2SourceVoice* voice, XAudio2Proxy* proxy) : m_voice(voice), m_proxy(proxy) {}

    void __stdcall GetVoiceDetails(XAudio2VoiceDetails* details) override;
    HRESULT __stdcall SetOutputVoices(const XAudio2VoiceSends* sends) override;
    HRESULT __stdcall SetEffectChain(const XAudio2EffectChain* chain) override;
    HRESULT __stdcall EnableEffect(UINT32 index, UINT32 op_set) override;
    HRESULT __stdcall DisableEffect(UINT32 index, UINT32 op_set) override;
    void __stdcall GetEffectState(UINT32 index, BOOL* enabled) override;
    HRESULT __stdcall SetEffectParameters(UINT32 index, const void* p, UINT32 size, UINT32 op_set) override;
    HRESULT __stdcall GetEffectParameters(UINT32 index, void* p, UINT32 size) override;
    HRESULT __stdcall SetFilterParameters(const XAudio2FilterParameters* p, UINT32 op_set) override;
    void __stdcall GetFilterParameters(XAudio2FilterParameters* p) override;
    HRESULT __stdcall SetOutputFilterParameters(IXAudio2Voice* dest, const XAudio2FilterParameters* p,
                                                UINT32 op_set) override;
    void __stdcall GetOutputFilterParameters(IXAudio2Voice* dest, XAudio2FilterParameters* p) override;
    HRESULT __stdcall SetVolume(float volume, UINT32 op_set) override;
    void __stdcall GetVolume(float* volume) override;
    HRESULT __stdcall SetChannelVolumes(UINT32 channels, const float* volumes, UINT32 op_set) override;
    void __stdcall GetChannelVolumes(UINT32 channels, float* volumes) override;
    // Records the matrix for recovery and always targets the mastering voice.
    HRESULT __stdcall SetOutputMatrix(IXAudio2Voice* dest, UINT32 source_channels, UINT32 dest_channels,
                                      const float* matrix, UINT32 op_set) override;
    void __stdcall GetOutputMatrix(IXAudio2Voice* dest, UINT32 source_channels, UINT32 dest_channels,
                                   float* matrix) override;
    void __stdcall DestroyVoice() override;
    HRESULT __stdcall Start(UINT32 flags, UINT32 op_set) override;
    HRESULT __stdcall Stop(UINT32 flags, UINT32 op_set) override;
    HRESULT __stdcall SubmitSourceBuffer(const XAudio2Buffer* buffer, const XAudio2BufferWma* wma) override;
    HRESULT __stdcall FlushSourceBuffers() override;
    HRESULT __stdcall Discontinuity() override;
    HRESULT __stdcall ExitLoop(UINT32 op_set) override;
    void __stdcall GetState(XAudio2VoiceState* state) override;
    HRESULT __stdcall SetFrequencyRatio(float ratio, UINT32 op_set) override;
    void __stdcall GetFrequencyRatio(float* ratio) override;
    HRESULT __stdcall SetSourceSampleRate(UINT32 sample_rate) override;

    IXAudio2SourceVoice* m_voice;  // 0x08  null while the device is lost

private:
    XAudio2Proxy* m_proxy;  // 0x10
};
static_assert(sizeof(XAudio2SourceVoiceProxy) == 0x18, "XAudio2SourceVoiceProxy size");

// Stands in for IXAudio2. It tracks one source voice and one mastering voice.
class XAudio2Proxy : public IXAudio2 {
public:
    enum State {
        kState_None = 0,
        kState_Ready = 1,
        kState_Reset = 2,    // release and recreate the device on the next Update
        kState_Restore = 3,  // device recreated, waiting for an output to recreate the voices
        kState_Failed = 4,
    };
    enum {
        kMaxSourceChannels = 6,  // GUESS: how the 12 matrix entries are split
        kMaxDestChannels = 2,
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
    bool IsReady() const { return m_state == kState_Ready; }
    IXAudio2MasteringVoice* GetMasteringVoice() const { return m_mastering ? m_mastering->m_voice : nullptr; }
    bool IsMuted() const {
        if (IXAudio2MasteringVoice* voice = GetMasteringVoice()) {
            float volume;
            voice->GetVolume(&volume);
            if (volume == 0.0f) return true;
        }
        return false;
    }

private:
    friend class XAudio2SourceVoiceProxy;

    int m_state;                                              // 0x08
    IXAudio2* m_device;                                       // 0x10
    XAudio2SourceVoiceProxy* m_source;                        // 0x18
    XAudio2MasteringVoiceProxy* m_mastering;                  // 0x20
    XAudio2EngineCallback* m_callback;                        // 0x28
    IXAudio2VoiceCallback* m_voice_callback;                  // 0x30
    int m_references;                                         // 0x38
    UINT32 m_source_channels;                                 // 0x3c
    UINT32 m_dest_channels;                                   // 0x40
    float m_matrix[kMaxSourceChannels * kMaxDestChannels];    // 0x44
    UINT32 m_op_set;                                          // 0x74
    WAVEFORMATEX* m_format;                                   // 0x78  owned copy
    UINT32 m_flags;                                           // 0x80
    float m_max_frequency_ratio;                              // 0x84
};
static_assert(sizeof(XAudio2Proxy) == 0x88, "XAudio2Proxy size");

}  // namespace AE
}  // namespace XG
