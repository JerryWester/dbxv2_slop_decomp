#pragma once
#include <cstdarg>

namespace XG {
// Game-side value-array wrapper, called externally. RTTI and constructor give
// a virtual destructor and this required 0x28-byte prefix. Value representation,
// array stride and remaining API/ownership details are not recovered here.
class OggyDataValues {
public:
    OggyDataValues();  // 0x1407973d0, empty until SetFormat
    explicit OggyDataValues(int count);
    virtual ~OggyDataValues();
    void SetCount(int count);  // 0x140797800
    void SetInt(int index, int value);
    void SetWideString(int index, const wchar_t* value);
    // GUESS: names (StoreTitle, #706). sub_140797a30 stores the value as a
    // number (type 4, converted to double); sub_140797b80 copies a 32-byte UI
    // value of type 3 or 4; sub_140797770 tests the number at +0x10.
    void SetInt64(int index, long long value);
    void SetValue(int index, const void* value);
    int IsNonzero(int index) const;
    // GUESS: name (OsqArchiveUI2, #844). sub_140797470 builds one value per
    // format letter: i integer, b boolean, w wide string. Zero on failure.
    int SetFormat(const char* format, va_list arguments);
    int GetCount() const;
    const void* GetData() const;
private:
    // Opaque words, not a byte buffer: retail callers carry no /GS cookie
    // for this local (TtlDeckSelect::vf09, #568).
    void* m_unknown08[4];
};
static_assert(sizeof(OggyDataValues) == 0x28, "observed local storage extent");
}  // namespace XG
