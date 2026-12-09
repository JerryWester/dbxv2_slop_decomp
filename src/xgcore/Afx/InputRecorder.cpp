#include "Afx/InputRecorder.h"
#include "Afx/InputCodec.h"
#include "XG/Heap.h"
#include <string.h>

namespace XG {
namespace Afx {

static_assert(sizeof(InputRecorder) == 0x38, "InputRecorder size");
static_assert(sizeof(InputCodecImpl<0>) == 0x30, "Basic input codec size");
static_assert(sizeof(ExtendedInputCodec<2>) == 0x38, "Extended input codec size");
static_assert(sizeof(ExtendedInputCodec<3>) == 0x38, "Mode 3 input codec size");

InputRecorder::InputRecorder()
    : m_codec(nullptr), m_buffer(nullptr), m_capacity(0), m_size(0), m_count(0),
      m_mode(static_cast<InputCompressMode>(0)) {}

InputRecorder::~InputRecorder() {
    ReleaseStorage();
}

ErrorCode InputRecorder::Create(unsigned __int64 capacity, InputCompressMode mode) {
    if (m_buffer || !capacity || mode < 0 || mode >= 5)
        return static_cast<ErrorCode>(-3);

    unsigned __int64 bytes = capacity * sizeof(unsigned int);
    m_buffer = ::operator new[](bytes, XgAlignedTag(), 16);
    if (!m_buffer)
        return kErrorCode_Failed;

    switch (mode) {
    case 0:
        m_codec = XG_NEW_ALIGNED(16) InputCodecImpl<0>();
        break;
    case 1:
        m_codec = XG_NEW_ALIGNED(16) InputCodecImpl<1>();
        break;
    case 2:
        m_codec = XG_NEW_ALIGNED(16) ExtendedInputCodec<2>();
        break;
    case 3:
        m_codec = XG_NEW_ALIGNED(16) ExtendedInputCodec<3>();
        break;
    case 4:
        m_codec = XG_NEW_ALIGNED(16) ExtendedInputCodec<4>();
        break;
    }

    if (!m_codec) {
        ::operator delete[](m_buffer);
        m_buffer = nullptr;
        return kErrorCode_Failed;
    }

    m_mode = mode;
    m_capacity = bytes;
    Clear();
    return kErrorCode_Success;
}

__forceinline void InputRecorder::ReleaseStorage() {
    if (m_codec) {
        delete m_codec;
        m_codec = nullptr;
    }
    if (m_buffer) {
        ::operator delete(m_buffer);
        m_buffer = nullptr;
    }
    m_count = 0;
    m_size = 0;
}

void InputRecorder::Release() {
    ReleaseStorage();
}

unsigned int InputRecorder::GetInput(unsigned __int64 index) const {
    if (!m_buffer)
        return 0;
    return m_codec->GetInput(index);
}

void InputRecorder::Begin() {
    if (m_buffer) {
        Clear();
        m_codec->Begin(m_buffer, m_capacity);
    }
}

__forceinline void InputRecorder::UpdateCounts() {
    m_size = m_codec->m_size;
    m_count = m_codec->m_count;
}

void InputRecorder::End() {
    if (m_buffer) {
        m_codec->End();
        UpdateCounts();
    }
}

void InputRecorder::Capture(unsigned int input) {
    if (m_buffer) {
        m_codec->Capture(input);
        UpdateCounts();
    }
}

void InputRecorder::Clear() {
    m_size = 0;
    m_count = 0;
}

int InputRecorder::CopyBuffer(const void* buffer, unsigned __int64 size) {
    if (!buffer || !m_buffer)
        return 0;

    if (size > m_capacity)
        size = m_capacity;
    memcpy(m_buffer, buffer, size);
    m_codec->Load(m_buffer, size);
    UpdateCounts();
    return 1;
}

}  // namespace Afx
}  // namespace XG
