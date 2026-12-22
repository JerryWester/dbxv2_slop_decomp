#pragma once
#include "XG/Api.h"
#include "XG/NonCopyable.h"

namespace XG {

class XGCORE_API TextBuffer : public NonCopyable<TextBuffer> {
    TextBuffer& operator=(const TextBuffer&) = delete;  // not exported

public:
    explicit TextBuffer(unsigned int max_lines = 80);
    ~TextBuffer();

    void Clear();
    unsigned int GetLineNum() const;
    const char* GetLine(unsigned int index) const;
    void WriteString(const char* text);

private:
    struct Impl;

    Impl* m_impl;                                // +0x00
    mutable alignas(8) unsigned char m_lock[0x28];  // +0x08 (Monitor / CRITICAL_SECTION)
};

}  // namespace XG
