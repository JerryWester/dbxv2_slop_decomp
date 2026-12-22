#pragma once
#include <cstdarg>

namespace XG {

// One argument or result of a script call, in the form the movie library
// takes it. GUESS: names.
struct OggyDataValue {
    enum Type {
        kBoolean = 3,
        kNumber = 4,
        kString = 5,
        kWideString = 6,
    };

    int type;
    int unknown04;
    void* unknown08;
    union {
        int boolean;
        double number;
        const char* string;
        const wchar_t* wide_string;
    };
    int length;  // of a string, in characters
    int unknown1c;
};
static_assert(sizeof(OggyDataValue) == 0x20, "OggyDataValue size");

// The arguments of a script call; owns copies of its strings.
class OggyDataValues {
public:
    OggyDataValues();  // 0x1407973d0, empty until SetFormat
    explicit OggyDataValues(int count);
    virtual ~OggyDataValues();
    void SetCount(unsigned int count);  // 0x140797800, frees the old values
    void SetInt(unsigned int index, int value);  // 0x1407977b0, stores a boolean
    void SetWideString(unsigned int index, const wchar_t* value);
    // GUESS: names (StoreTitle, #706).
    void SetInt64(unsigned int index, long long value);     // 0x140797a30
    void SetValue(unsigned int index, const void* value);  // 0x140797b80, booleans and numbers only
    int IsNonzero(unsigned int index) const;               // 0x140797770, of a boolean
    long long GetInt64(unsigned int index) const;          // 0x140797790
    // GUESS: name (OsqArchiveUI2, #844). Builds one value per format letter:
    // b boolean, d double, i integer, s string, w wide string. Zero on failure.
    int SetFormat(const char* format, va_list arguments);  // 0x140797470
    int GetCount() const;
    const void* GetData() const;

private:
    void Clear(unsigned int index);   // 0x1407979a0
    void StoreBoolean(unsigned int index, int value);
    void StoreNumber(unsigned int index, double value);
    void StoreString(unsigned int index, const char* value);
    void StoreWideString(unsigned int index, const wchar_t* value);

    unsigned int m_count;      // +0x08
    OggyDataValue* m_values;   // +0x10
    wchar_t** m_wide_strings;  // +0x18
    char** m_strings;          // +0x20
};
static_assert(sizeof(OggyDataValues) == 0x28, "observed local storage extent");
}  // namespace XG
