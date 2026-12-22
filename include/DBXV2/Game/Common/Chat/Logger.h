#pragma once

namespace XG { namespace Game { namespace Common { namespace Chat {
class ScrollContext;
class LogScrollView;

// Only the 0x92-byte extent copied by the owned caller is known.
// The record's complete type, fields and allocation remain external.
struct LoggerRecordView {
    unsigned char bytes[0x92];
};
static_assert(sizeof(LoggerRecordView) == 0x92, "owned fixed copy extent");

// C666/C671: sized polymorphic prefix; no Logger bodies are implemented here.
class Logger {
public:
    Logger();
    virtual ~Logger();
    void sub_1402a4480();
    unsigned int sub_1402a44e0() const;
    unsigned int sub_1402a4550() const;
    int sub_1402a46d0(int index) const;
    const wchar_t* sub_1402a4590(int index) const;
    const wchar_t* sub_1402a4560(int index) const;
    void sub_1402a44f0(unsigned char* color, int index) const;
    const LoggerRecordView* sub_1402a45c0(int index) const;
private:
    unsigned char m_opaque08[0x30];
    ScrollContext* m_context;  // +0x38; accessed through the owned parent at +0x40
    friend class LogScrollView;
};
static_assert(sizeof(Logger) == 0x40, "C666 embedded Logger extent");
static_assert(alignof(Logger) == 8, "C666 member alignment");
}}}}
