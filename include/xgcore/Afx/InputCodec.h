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
class ExtendedInputCodec : public InputCodecImpl<Mode> {
public:
    ExtendedInputCodec() : m_unk30(0) {}

private:
    unsigned __int64 m_unk30;
};

template <>
class ExtendedInputCodec<3> : public InputCodecImpl<3> {
public:
    ExtendedInputCodec() : m_unk30(0), m_unk34(false) {}

private:
    unsigned int m_unk30;
    bool m_unk34;
};

template <> void InputCodecImpl<0>::Capture(unsigned int input);
template <> void InputCodecImpl<1>::Capture(unsigned int input);
template <> unsigned int InputCodecImpl<0>::GetInput(unsigned __int64 index) const;
template <> unsigned int InputCodecImpl<1>::GetInput(unsigned __int64 index) const;
template <> int InputCodecImpl<0>::Load(void* buffer, unsigned __int64 size);
template <> int InputCodecImpl<1>::Load(void* buffer, unsigned __int64 size);

}  // namespace Afx
}  // namespace XG
