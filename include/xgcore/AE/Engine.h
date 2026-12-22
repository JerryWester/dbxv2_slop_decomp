#pragma once
// XG audio engine: streams that pull float samples from a callback and play
// them through XAudio2 2.7.
#include "XG/Api.h"
#include "XG/ErrorCode.h"
#include "AE/XAudio27.h"
#include <vector>

namespace XG {
namespace AE {

struct EngineDesc;  // not read by this build

enum EngineStatus {
    kEngineStatus_Stopped = 0,  // GUESS names
    kEngineStatus_Running = 1,
};

// Fills buffers[channel][0..samples) and returns the number of samples written.
typedef unsigned int (*StreamCallback)(unsigned int channels, float* buffers[], unsigned int samples, void* arg);

// GUESS: names of the virtual slots of IStream and IEngine.
class IStream {
public:
    virtual ~IStream() {}
    virtual ErrorCode Initialize() = 0;            // [1]
    virtual void Finalize() = 0;                   // [2]
    virtual void Start() = 0;                      // [3]
    virtual void Stop() = 0;                       // [4]
    virtual void SetVolumeLevel(float level) = 0;  // [5]
    virtual float GetVolumeLevel() = 0;            // [6]
};

struct StreamFormat {
    StreamFormat() : channels(0), bits(0), sample_rate(0), output_channels(0) {}

    int channels;         // 0x00
    int bits;             // 0x04
    int sample_rate;      // 0x08
    int output_channels;  // 0x0c  1 or 2: downmix target
};

class IEngine {
public:
    virtual ~IEngine() {}
    virtual ErrorCode Initialize(const EngineDesc& desc) = 0;                                  // [1]
    virtual void Finalize() = 0;                                                               // [2]
    virtual ErrorCode Sync() = 0;                                                              // [3]
    virtual ErrorCode CreateStream(IStream*& stream, StreamCallback callback, void* arg) = 0;  // [4]
    virtual void ReleaseStream(IStream* stream) = 0;                                           // [5]
    virtual void SetOutputChannels(int channels) = 0;                                          // [6]
    virtual int GetOutputChannels() = 0;                                                       // [7]
    virtual const StreamFormat* GetFormat() const = 0;                                         // [8]
    virtual void GetStreams(std::vector<IStream*>& streams) = 0;                               // [9]
    virtual void ResetDevice() = 0;                                                            // [10]
};

XGCORE_API IEngine* GetEngine();
XGCORE_API ErrorCode Initialize(const EngineDesc& desc);
XGCORE_API void Finalize();
#ifdef XGCORE_EXPORTS
// LTCG inlined Sync into the frame function of the application framework.
extern IEngine* s_engine;  // dat_1805c2d48
XGCORE_API inline ErrorCode Sync() {
    if (s_engine) s_engine->Sync();
    return kErrorCode_Success;
}
#else
XGCORE_API ErrorCode Sync();
#endif
XGCORE_API EngineStatus GetStatus();
XGCORE_API ErrorCode CreateStream(IStream*& stream, StreamCallback callback, void* arg);
XGCORE_API void ReleaseStream(IStream* stream);
XGCORE_API int GetOutputChannels();
XGCORE_API void SetVolumeLevel(IStream* stream, float level);
XGCORE_API float GetVolumeLevel(IStream* stream);
XGCORE_API float DecibelsToAmpRatio(float decibels);
XGCORE_API float AmpRatioToDecibels(float ratio);
XGCORE_API IXAudio2* GetXAudio2();
XGCORE_API IXAudio2MasteringVoice* GetXAudio2MasteringVoice();

}  // namespace AE
}  // namespace XG
