#pragma once
// The parts of the XAudio2 2.7 COM API that the audio engine uses. The Windows
// SDK only ships 2.8 and later, whose IXAudio2 has a different vtable.
#include <windows.h>
#include <mmreg.h>

struct IXAudio2;
struct IXAudio2MasteringVoice;

struct XAudio2VoiceSends;
struct XAudio2EffectChain;
struct XAudio2FilterParameters;
struct XAudio2PerformanceData;
struct XAudio2DebugConfiguration;
struct XAudio2BufferWma;
struct IXAudio2VoiceCallback;
struct IXAudio2SubmixVoice;

#pragma pack(push, 1)
struct XAudio2DeviceDetails {
    WCHAR device_id[256];                // 0x000
    WCHAR display_name[256];             // 0x200
    UINT32 role;                         // 0x400  8: default game device
    WAVEFORMATEXTENSIBLE output_format;  // 0x404
};

struct XAudio2Buffer {
    UINT32 flags;              // 0x00
    UINT32 audio_bytes;        // 0x04
    const BYTE* audio_data;    // 0x08
    UINT32 play_begin;         // 0x10
    UINT32 play_length;        // 0x14
    UINT32 loop_begin;         // 0x18
    UINT32 loop_length;        // 0x1c
    UINT32 loop_count;         // 0x20
    void* context;             // 0x24
};

struct XAudio2VoiceState {
    void* current_buffer_context;  // 0x00
    UINT32 buffers_queued;         // 0x08
    UINT64 samples_played;         // 0x0c
};

struct XAudio2VoiceDetails {
    UINT32 creation_flags;     // 0x00
    UINT32 input_channels;     // 0x04
    UINT32 input_sample_rate;  // 0x08
};
#pragma pack(pop)

struct IXAudio2EngineCallback {
    virtual void __stdcall OnProcessingPassStart() = 0;                                                         // [0]
    virtual void __stdcall OnProcessingPassEnd() = 0;                                                           // [1]
    virtual void __stdcall OnCriticalError(HRESULT error) = 0;                                                  // [2]
};

struct IXAudio2Voice {
    virtual void __stdcall GetVoiceDetails(XAudio2VoiceDetails* details) = 0;                                  // [0]
    virtual HRESULT __stdcall SetOutputVoices(const XAudio2VoiceSends* sends) = 0;                              // [1]
    virtual HRESULT __stdcall SetEffectChain(const XAudio2EffectChain* chain) = 0;                              // [2]
    virtual HRESULT __stdcall EnableEffect(UINT32 index, UINT32 op_set) = 0;                                    // [3]
    virtual HRESULT __stdcall DisableEffect(UINT32 index, UINT32 op_set) = 0;                                   // [4]
    virtual void __stdcall GetEffectState(UINT32 index, BOOL* enabled) = 0;                                     // [5]
    virtual HRESULT __stdcall SetEffectParameters(UINT32 index, const void* p, UINT32 size, UINT32 op_set) = 0; // [6]
    virtual HRESULT __stdcall GetEffectParameters(UINT32 index, void* p, UINT32 size) = 0;                      // [7]
    virtual HRESULT __stdcall SetFilterParameters(const XAudio2FilterParameters* p, UINT32 op_set) = 0;         // [8]
    virtual void __stdcall GetFilterParameters(XAudio2FilterParameters* p) = 0;                                 // [9]
    virtual HRESULT __stdcall SetOutputFilterParameters(IXAudio2Voice* dest, const XAudio2FilterParameters* p,
                                                        UINT32 op_set) = 0;                                     // [10]
    virtual void __stdcall GetOutputFilterParameters(IXAudio2Voice* dest, XAudio2FilterParameters* p) = 0;      // [11]
    virtual HRESULT __stdcall SetVolume(float volume, UINT32 op_set = 0) = 0;                                   // [12]
    virtual void __stdcall GetVolume(float* volume) = 0;                                                        // [13]
    virtual HRESULT __stdcall SetChannelVolumes(UINT32 channels, const float* volumes, UINT32 op_set = 0) = 0;  // [14]
    virtual void __stdcall GetChannelVolumes(UINT32 channels, float* volumes) = 0;                              // [15]
    virtual HRESULT __stdcall SetOutputMatrix(IXAudio2Voice* dest, UINT32 source_channels, UINT32 dest_channels,
                                              const float* matrix, UINT32 op_set = 0) = 0;                      // [16]
    virtual void __stdcall GetOutputMatrix(IXAudio2Voice* dest, UINT32 source_channels, UINT32 dest_channels,
                                           float* matrix) = 0;                                                  // [17]
    virtual void __stdcall DestroyVoice() = 0;                                                                  // [18]
};

struct IXAudio2MasteringVoice : IXAudio2Voice {};

struct IXAudio2SourceVoice : IXAudio2Voice {
    virtual HRESULT __stdcall Start(UINT32 flags, UINT32 op_set = 0) = 0;                                       // [19]
    virtual HRESULT __stdcall Stop(UINT32 flags, UINT32 op_set = 0) = 0;                                        // [20]
    virtual HRESULT __stdcall SubmitSourceBuffer(const XAudio2Buffer* buffer,
                                                 const XAudio2BufferWma* wma = nullptr) = 0;                    // [21]
    virtual HRESULT __stdcall FlushSourceBuffers() = 0;                                                         // [22]
    virtual HRESULT __stdcall Discontinuity() = 0;                                                              // [23]
    virtual HRESULT __stdcall ExitLoop(UINT32 op_set = 0) = 0;                                                  // [24]
    virtual void __stdcall GetState(XAudio2VoiceState* state) = 0;                                              // [25]
    virtual HRESULT __stdcall SetFrequencyRatio(float ratio, UINT32 op_set = 0) = 0;                            // [26]
    virtual void __stdcall GetFrequencyRatio(float* ratio) = 0;                                                 // [27]
    virtual HRESULT __stdcall SetSourceSampleRate(UINT32 sample_rate) = 0;                                      // [28]
};

struct IXAudio2 : IUnknown {
    virtual HRESULT __stdcall GetDeviceCount(UINT32* count) = 0;                                                // [3]
    virtual HRESULT __stdcall GetDeviceDetails(UINT32 index, XAudio2DeviceDetails* details) = 0;                // [4]
    virtual HRESULT __stdcall Initialize(UINT32 flags = 0, UINT32 processor = 0xffffffff) = 0;                  // [5]
    virtual HRESULT __stdcall RegisterForCallbacks(IXAudio2EngineCallback* callback) = 0;                       // [6]
    virtual void __stdcall UnregisterForCallbacks(IXAudio2EngineCallback* callback) = 0;                        // [7]
    virtual HRESULT __stdcall CreateSourceVoice(IXAudio2SourceVoice** voice, const WAVEFORMATEX* format,
                                                UINT32 flags = 0, float max_frequency_ratio = 2.0f,
                                                IXAudio2VoiceCallback* callback = nullptr,
                                                const XAudio2VoiceSends* sends = nullptr,
                                                const XAudio2EffectChain* chain = nullptr) = 0;                 // [8]
    virtual HRESULT __stdcall CreateSubmixVoice(IXAudio2SubmixVoice** voice, UINT32 channels, UINT32 sample_rate,
                                                UINT32 flags = 0, UINT32 stage = 0,
                                                const XAudio2VoiceSends* sends = nullptr,
                                                const XAudio2EffectChain* chain = nullptr) = 0;                 // [9]
    virtual HRESULT __stdcall CreateMasteringVoice(IXAudio2MasteringVoice** voice, UINT32 channels = 0,
                                                   UINT32 sample_rate = 0, UINT32 flags = 0,
                                                   UINT32 device_index = 0,
                                                   const XAudio2EffectChain* chain = nullptr) = 0;              // [10]
    virtual HRESULT __stdcall StartEngine() = 0;                                                                // [11]
    virtual void __stdcall StopEngine() = 0;                                                                    // [12]
    virtual HRESULT __stdcall CommitChanges(UINT32 op_set) = 0;                                                 // [13]
    virtual void __stdcall GetPerformanceData(XAudio2PerformanceData* data) = 0;                                // [14]
    virtual void __stdcall SetDebugConfiguration(const XAudio2DebugConfiguration* config, void* reserved = nullptr) = 0;  // [15]
};
