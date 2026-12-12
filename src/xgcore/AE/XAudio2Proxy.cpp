#include "AE/XAudio2Proxy.h"
#include "XG/Heap.h"
#include <string.h>

namespace XG {
namespace AE {

void __stdcall XAudio2EngineCallback::OnProcessingPassStart() {}

void __stdcall XAudio2EngineCallback::OnProcessingPassEnd() {}

void __stdcall XAudio2EngineCallback::OnCriticalError(HRESULT) { m_proxy->Reset(); }

XAudio2Proxy::XAudio2Proxy(IXAudio2* device)
    : m_state(kState_None), m_device(device), m_source(nullptr), m_mastering(nullptr), m_references(1),
      m_source_channels(0), m_dest_channels(0), m_op_set(0) {
    m_flags = 0;
    m_max_frequency_ratio = 0.0f;
    m_format = nullptr;
    memset(m_matrix, 0, sizeof(m_matrix));
    m_callback = new (nullptr, 0, nullptr) XAudio2EngineCallback(this);
    device->RegisterForCallbacks(m_callback);
    m_state = kState_Ready;
}

// Recreates the device after Reset, then its voices once an output device exists.
void XAudio2Proxy::Update() {
    if (m_state == kState_Reset || m_state == kState_Restore) {
        XAudio2VoiceDetails voice_details;
        if (m_state == kState_Reset) {
            if (m_source && m_source->m_voice) {
                m_source->m_voice->Stop(0);
                m_source->m_voice->FlushSourceBuffers();
                m_source->m_voice->DestroyVoice();
                m_source->m_voice = nullptr;
            }
            if (m_mastering && m_mastering->m_voice) {
                m_mastering->m_voice->DestroyVoice();
                m_mastering->m_voice = nullptr;
            }
            if (m_callback) {
                m_device->UnregisterForCallbacks(m_callback);
                delete m_callback;
                m_callback = nullptr;
            }
            if (m_device) {
                m_device->Release();
                m_device = nullptr;
            }
            if (XAudio2Create(&m_device) < 0) {
                m_state = kState_Failed;
                return;
            }
            m_callback = new (nullptr, 0, nullptr) XAudio2EngineCallback(this);
            m_device->RegisterForCallbacks(m_callback);
            m_state = kState_Restore;
        }

        UINT32 count;
        m_device->GetDeviceCount(&count);
        if (count > 0) {
            XAudio2DeviceDetails device_details;
            m_device->GetDeviceDetails(0, &device_details);
            if (m_device->CreateMasteringVoice(&m_mastering->m_voice, 0, 48000, 0, 0, nullptr) >= 0) {
                m_mastering->m_voice->GetVoiceDetails(&voice_details);
                if (m_source) {
                    if (m_device->CreateSourceVoice(&m_source->m_voice, m_format, m_flags, m_max_frequency_ratio,
                                                    m_voice_callback, nullptr, nullptr) < 0) {
                        m_state = kState_Failed;
                        return;
                    }
                    if (voice_details.input_channels == 2) {
                        m_source->m_voice->SetOutputMatrix(m_mastering->m_voice, m_source_channels, m_dest_channels,
                                                           m_matrix, 0);
                    }
                    m_source->m_voice->Start(0);
                }
                m_state = kState_Ready;
            }
        }
    }
}

HRESULT __stdcall XAudio2Proxy::QueryInterface(REFIID iid, void** out) {
    if (IsReady()) return m_device->QueryInterface(iid, out);
    return S_FALSE;
}

// The count is kept but never checked: the proxy is not deleted through it.
ULONG __stdcall XAudio2Proxy::AddRef() {
    if (IsReady()) ++m_references;
    return 1;
}

ULONG __stdcall XAudio2Proxy::Release() {
    if (IsReady()) --m_references;
    return 1;
}

HRESULT __stdcall XAudio2Proxy::GetDeviceCount(UINT32* count) {
    if (IsReady()) return m_device->GetDeviceCount(count);
    return S_FALSE;
}

HRESULT __stdcall XAudio2Proxy::GetDeviceDetails(UINT32 index, XAudio2DeviceDetails* details) {
    if (IsReady()) return m_device->GetDeviceDetails(index, details);
    return S_FALSE;
}

HRESULT __stdcall XAudio2Proxy::Initialize(UINT32, UINT32) { return S_FALSE; }

HRESULT __stdcall XAudio2Proxy::RegisterForCallbacks(IXAudio2EngineCallback*) { return S_FALSE; }

void __stdcall XAudio2Proxy::UnregisterForCallbacks(IXAudio2EngineCallback*) {}

HRESULT __stdcall XAudio2Proxy::CreateSourceVoice(IXAudio2SourceVoice** voice, const WAVEFORMATEX* format,
                                                  UINT32 flags, float max_frequency_ratio,
                                                  IXAudio2VoiceCallback* callback, const XAudio2VoiceSends*,
                                                  const XAudio2EffectChain* chain) {
    if (IsReady()) {
        if (m_format) {
            delete m_format;
            m_format = nullptr;
        }
        m_format = reinterpret_cast<WAVEFORMATEX*>(
            new (nullptr, 0, nullptr) unsigned char[sizeof(WAVEFORMATEX) + format->cbSize]);
        memcpy(m_format, format, sizeof(WAVEFORMATEX) + format->cbSize);
        m_flags = flags;
        m_max_frequency_ratio = max_frequency_ratio;
        m_voice_callback = callback;
        HRESULT hr = m_device->CreateSourceVoice(voice, format, flags, max_frequency_ratio, callback, nullptr, chain);
        if (hr >= 0) {
            m_source = new (nullptr, 0, nullptr) XAudio2SourceVoiceProxy(*voice, this);
            *voice = m_source;
        }
        return hr;
    }
    return S_FALSE;
}

HRESULT __stdcall XAudio2Proxy::CreateSubmixVoice(IXAudio2SubmixVoice**, UINT32, UINT32, UINT32, UINT32,
                                                  const XAudio2VoiceSends*, const XAudio2EffectChain*) {
    return S_FALSE;
}

HRESULT __stdcall XAudio2Proxy::CreateMasteringVoice(IXAudio2MasteringVoice** voice, UINT32 channels,
                                                     UINT32 sample_rate, UINT32 flags, UINT32 device_index,
                                                     const XAudio2EffectChain* chain) {
    if (IsReady()) {
        HRESULT hr = m_device->CreateMasteringVoice(voice, channels, sample_rate, flags, device_index, chain);
        if (hr >= 0) {
            m_mastering = new (nullptr, 0, nullptr) XAudio2MasteringVoiceProxy(*voice, this);
            *voice = m_mastering;
        }
        return hr;
    }
    return S_FALSE;
}

HRESULT __stdcall XAudio2Proxy::StartEngine() { return S_FALSE; }

void __stdcall XAudio2Proxy::StopEngine() { m_device->StopEngine(); }

HRESULT __stdcall XAudio2Proxy::CommitChanges(UINT32 op_set) {
    if (IsReady()) return m_device->CommitChanges(op_set);
    return S_OK;
}

void __stdcall XAudio2Proxy::GetPerformanceData(XAudio2PerformanceData*) {}

void __stdcall XAudio2Proxy::SetDebugConfiguration(const XAudio2DebugConfiguration*, void*) {}

void __stdcall XAudio2SourceVoiceProxy::GetVoiceDetails(XAudio2VoiceDetails*) {}

HRESULT __stdcall XAudio2SourceVoiceProxy::SetOutputVoices(const XAudio2VoiceSends*) { return S_FALSE; }

HRESULT __stdcall XAudio2SourceVoiceProxy::SetEffectChain(const XAudio2EffectChain*) { return S_FALSE; }

HRESULT __stdcall XAudio2SourceVoiceProxy::EnableEffect(UINT32, UINT32) { return S_FALSE; }

HRESULT __stdcall XAudio2SourceVoiceProxy::DisableEffect(UINT32, UINT32) { return S_FALSE; }

void __stdcall XAudio2SourceVoiceProxy::GetEffectState(UINT32, BOOL*) {}

HRESULT __stdcall XAudio2SourceVoiceProxy::SetEffectParameters(UINT32, const void*, UINT32, UINT32) {
    return S_FALSE;
}

HRESULT __stdcall XAudio2SourceVoiceProxy::GetEffectParameters(UINT32, void*, UINT32) { return S_FALSE; }

HRESULT __stdcall XAudio2SourceVoiceProxy::SetFilterParameters(const XAudio2FilterParameters*, UINT32) {
    return S_FALSE;
}

void __stdcall XAudio2SourceVoiceProxy::GetFilterParameters(XAudio2FilterParameters*) {}

HRESULT __stdcall XAudio2SourceVoiceProxy::SetOutputFilterParameters(IXAudio2Voice*,
                                                                     const XAudio2FilterParameters*, UINT32) {
    return S_FALSE;
}

void __stdcall XAudio2SourceVoiceProxy::GetOutputFilterParameters(IXAudio2Voice*, XAudio2FilterParameters*) {}

HRESULT __stdcall XAudio2SourceVoiceProxy::SetVolume(float, UINT32) { return S_FALSE; }

void __stdcall XAudio2SourceVoiceProxy::GetVolume(float*) {}

HRESULT __stdcall XAudio2SourceVoiceProxy::SetChannelVolumes(UINT32, const float*, UINT32) { return S_FALSE; }

void __stdcall XAudio2SourceVoiceProxy::GetChannelVolumes(UINT32, float*) {}

HRESULT __stdcall XAudio2SourceVoiceProxy::SetOutputMatrix(IXAudio2Voice*, UINT32 source_channels,
                                                           UINT32 dest_channels, const float* matrix, UINT32 op_set) {
    if (m_proxy->IsReady()) {
        IXAudio2MasteringVoice* mastering = m_proxy->m_mastering->m_voice;
        m_proxy->m_source_channels = source_channels;
        m_proxy->m_dest_channels = dest_channels;
        memcpy(m_proxy->m_matrix, matrix, sizeof(m_proxy->m_matrix));
        m_proxy->m_op_set = op_set;
        return m_voice->SetOutputMatrix(mastering, source_channels, dest_channels, matrix, op_set);
    }
    return S_FALSE;
}

void __stdcall XAudio2SourceVoiceProxy::GetOutputMatrix(IXAudio2Voice*, UINT32, UINT32, float*) {}

void __stdcall XAudio2SourceVoiceProxy::DestroyVoice() {
    if (m_voice) m_voice->DestroyVoice();
}

HRESULT __stdcall XAudio2SourceVoiceProxy::Start(UINT32 flags, UINT32 op_set) {
    if (m_proxy->IsReady()) return m_voice->Start(flags, op_set);
    return S_FALSE;
}

HRESULT __stdcall XAudio2SourceVoiceProxy::Stop(UINT32 flags, UINT32 op_set) {
    if (m_proxy->IsReady()) return m_voice->Stop(flags, op_set);
    return S_FALSE;
}

HRESULT __stdcall XAudio2SourceVoiceProxy::SubmitSourceBuffer(const XAudio2Buffer* buffer,
                                                              const XAudio2BufferWma* wma) {
    if (m_proxy->IsReady()) return m_voice->SubmitSourceBuffer(buffer, wma);
    return S_OK;
}

HRESULT __stdcall XAudio2SourceVoiceProxy::FlushSourceBuffers() {
    if (m_proxy->IsReady()) return m_voice->FlushSourceBuffers();
    return S_FALSE;
}

HRESULT __stdcall XAudio2SourceVoiceProxy::Discontinuity() { return S_FALSE; }

HRESULT __stdcall XAudio2SourceVoiceProxy::ExitLoop(UINT32) { return S_FALSE; }

void __stdcall XAudio2SourceVoiceProxy::GetState(XAudio2VoiceState* state) {
    if (m_proxy->IsReady()) {
        m_voice->GetState(state);
        return;
    }
    state->buffers_queued = 0;
}

HRESULT __stdcall XAudio2SourceVoiceProxy::SetFrequencyRatio(float ratio, UINT32) {
    if (m_proxy->IsReady()) return m_voice->SetFrequencyRatio(ratio);
    return S_FALSE;
}

void __stdcall XAudio2SourceVoiceProxy::GetFrequencyRatio(float*) {}

HRESULT __stdcall XAudio2SourceVoiceProxy::SetSourceSampleRate(UINT32) { return S_FALSE; }

void __stdcall XAudio2MasteringVoiceProxy::GetVoiceDetails(XAudio2VoiceDetails* details) {
    m_voice->GetVoiceDetails(details);
}

HRESULT __stdcall XAudio2MasteringVoiceProxy::SetOutputVoices(const XAudio2VoiceSends*) { return S_FALSE; }

HRESULT __stdcall XAudio2MasteringVoiceProxy::SetEffectChain(const XAudio2EffectChain*) { return S_FALSE; }

HRESULT __stdcall XAudio2MasteringVoiceProxy::EnableEffect(UINT32, UINT32) { return S_FALSE; }

HRESULT __stdcall XAudio2MasteringVoiceProxy::DisableEffect(UINT32, UINT32) { return S_FALSE; }

void __stdcall XAudio2MasteringVoiceProxy::GetEffectState(UINT32, BOOL*) {}

HRESULT __stdcall XAudio2MasteringVoiceProxy::SetEffectParameters(UINT32, const void*, UINT32, UINT32) {
    return S_FALSE;
}

HRESULT __stdcall XAudio2MasteringVoiceProxy::GetEffectParameters(UINT32, void*, UINT32) { return S_FALSE; }

HRESULT __stdcall XAudio2MasteringVoiceProxy::SetFilterParameters(const XAudio2FilterParameters*, UINT32) {
    return S_FALSE;
}

void __stdcall XAudio2MasteringVoiceProxy::GetFilterParameters(XAudio2FilterParameters*) {}

HRESULT __stdcall XAudio2MasteringVoiceProxy::SetOutputFilterParameters(IXAudio2Voice*,
                                                                        const XAudio2FilterParameters*, UINT32) {
    return S_FALSE;
}

void __stdcall XAudio2MasteringVoiceProxy::GetOutputFilterParameters(IXAudio2Voice*, XAudio2FilterParameters*) {}

HRESULT __stdcall XAudio2MasteringVoiceProxy::SetVolume(float, UINT32) { return S_FALSE; }

void __stdcall XAudio2MasteringVoiceProxy::GetVolume(float*) {}

HRESULT __stdcall XAudio2MasteringVoiceProxy::SetChannelVolumes(UINT32, const float*, UINT32) { return S_FALSE; }

void __stdcall XAudio2MasteringVoiceProxy::GetChannelVolumes(UINT32, float*) {}

HRESULT __stdcall XAudio2MasteringVoiceProxy::SetOutputMatrix(IXAudio2Voice*, UINT32, UINT32, const float*, UINT32) {
    return S_FALSE;
}

void __stdcall XAudio2MasteringVoiceProxy::GetOutputMatrix(IXAudio2Voice*, UINT32, UINT32, float*) {}

void __stdcall XAudio2MasteringVoiceProxy::DestroyVoice() { m_voice->DestroyVoice(); }

}  // namespace AE
}  // namespace XG
