#pragma once

namespace XG {
// Game-side value-array wrapper, called externally. RTTI and constructor give
// a virtual destructor and this required 0x28-byte prefix. Value representation,
// array stride and remaining API/ownership details are not recovered here.
class OggyDataValues {
public:
    explicit OggyDataValues(int count);
    virtual ~OggyDataValues();
    void SetInt(int index, int value);
    void SetWideString(int index, const wchar_t* value);
    int GetCount() const;
    const void* GetData() const;
private:
    // Opaque words, not a byte buffer: retail callers carry no /GS cookie
    // for this local (TtlDeckSelect::vf09, #568).
    void* m_unknown08[4];
};
static_assert(sizeof(OggyDataValues) == 0x28, "observed local storage extent");
}  // namespace XG
