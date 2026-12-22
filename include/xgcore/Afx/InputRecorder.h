#pragma once
#include "XG/Api.h"
#include "XG/ErrorCode.h"
#include "XG/NonCopyable.h"

namespace XG {
namespace Afx {

enum InputCompressMode : int;
class InputCodec;

class XGCORE_API InputRecorder : public NonCopyable<InputRecorder> {
    InputRecorder& operator=(const InputRecorder&) = delete;  // not exported

public:
    InputRecorder();
    virtual ~InputRecorder();

    ErrorCode Create(unsigned __int64 capacity, InputCompressMode mode);
    void Release();
    unsigned int GetInput(unsigned __int64 index) const;
    void Begin();
    void End();
    void Capture(unsigned int input);
    void Clear();
    int CopyBuffer(const void* buffer, unsigned __int64 size);

private:
    void UpdateCounts();
    void ReleaseStorage();

    InputCodec* m_codec;
    void* m_buffer;
    unsigned __int64 m_capacity;
    unsigned __int64 m_size;
    unsigned __int64 m_count;
    InputCompressMode m_mode;
};

}  // namespace Afx
}  // namespace XG
