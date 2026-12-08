#pragma once

namespace XG {
namespace Afx {

class InputCodec {
public:
    virtual ~InputCodec() {}
    virtual void Begin(void* buffer, unsigned __int64 capacity) = 0;
    virtual void End() = 0;
    virtual void Capture(unsigned int input) = 0;
    virtual unsigned int GetInput(unsigned __int64 index) const = 0;
    virtual int Load(void* buffer, unsigned __int64 size) = 0;

    unsigned __int64 m_count;
    unsigned __int64 m_size;
};

// The five backend vtables are distinct. Their methods are defined outside this recorder unit.
template <int Mode>
class InputCodecImpl : public InputCodec {
public:
    InputCodecImpl() : m_buffer(nullptr), m_cursor(nullptr), m_capacity(0) {}
    void Begin(void* buffer, unsigned __int64 capacity) override;
    void End() override;
    void Capture(unsigned int input) override;
    unsigned int GetInput(unsigned __int64 index) const override;
    int Load(void* buffer, unsigned __int64 size) override;

protected:
    unsigned char* m_buffer;
    unsigned char* m_cursor;
    unsigned __int64 m_capacity;
};

template <int Mode>
class ExtendedInputCodec : public InputCodec {
public:
    ExtendedInputCodec()
        : m_buffer(nullptr), m_cursor(nullptr), m_capacity(0), m_last_input(0), m_repeats(0) {}

    void Begin(void* buffer, unsigned __int64 capacity) override;
    void End() override;
    void Capture(unsigned int input) override;
    unsigned int GetInput(unsigned __int64 index) const override;
    int Load(void* buffer, unsigned __int64 size) override;

private:
    unsigned char* m_buffer;
    unsigned char* m_cursor;
    unsigned __int64 m_capacity;
    unsigned int m_last_input;
    unsigned int m_repeats;
};

template <>
class ExtendedInputCodec<3> : public InputCodec {
public:
    ExtendedInputCodec()
        : m_buffer(nullptr), m_cursor(nullptr), m_capacity(0), m_last_input(0), m_run_length(0) {}

    void Begin(void* buffer, unsigned __int64 capacity) override;
    void End() override;
    void Capture(unsigned int input) override;
    unsigned int GetInput(unsigned __int64 index) const override;
    int Load(void* buffer, unsigned __int64 size) override;

private:
    unsigned char* m_buffer;
    unsigned char* m_cursor;
    unsigned __int64 m_capacity;
    unsigned int m_last_input;
    unsigned char m_run_length;
};

template <> void ExtendedInputCodec<2>::End();
template <> void ExtendedInputCodec<2>::Capture(unsigned int input);
template <> unsigned int ExtendedInputCodec<2>::GetInput(unsigned __int64 index) const;
template <> int ExtendedInputCodec<2>::Load(void* buffer, unsigned __int64 size);
template <> void ExtendedInputCodec<4>::End();
template <> void ExtendedInputCodec<4>::Capture(unsigned int input);
template <> unsigned int ExtendedInputCodec<4>::GetInput(unsigned __int64 index) const;
template <> int ExtendedInputCodec<4>::Load(void* buffer, unsigned __int64 size);

template <> void InputCodecImpl<0>::Capture(unsigned int input);
template <> void InputCodecImpl<1>::Capture(unsigned int input);
template <> unsigned int InputCodecImpl<0>::GetInput(unsigned __int64 index) const;
template <> unsigned int InputCodecImpl<1>::GetInput(unsigned __int64 index) const;
template <> int InputCodecImpl<0>::Load(void* buffer, unsigned __int64 size);
template <> int InputCodecImpl<1>::Load(void* buffer, unsigned __int64 size);

}  // namespace Afx
}  // namespace XG
