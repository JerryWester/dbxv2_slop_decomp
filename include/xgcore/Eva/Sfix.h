#pragma once

namespace XG {
namespace Eva {

// 32.32 fixed point.
struct SfixPolicy64 {
    typedef __int64 Value;
    enum { FRACTION_BITS = 32 };
};

// GUESS: has a user copy constructor (it is passed and returned through
// memory, not in a register).
template <class Policy>
struct Sfix {
    typedef typename Policy::Value Value;

    Sfix() {}
    Sfix(const Sfix& other) : value(other.value) {}

    static Value One() { return static_cast<Value>(1) << Policy::FRACTION_BITS; }
    static Sfix FromRaw(Value v) { Sfix s; s.value = v; return s; }
    static Sfix FromInt(int i) { return FromRaw(static_cast<Value>(i) << Policy::FRACTION_BITS); }
    static Sfix FromFloat(float f) { return FromRaw(static_cast<Value>(f * static_cast<float>(One()))); }

    int ToInt() const { return static_cast<int>(value >> Policy::FRACTION_BITS); }
    float ToFloat() const {
        Value v = value;
        return static_cast<float>(v & 0xffffffff) / static_cast<float>(One()) +
               static_cast<float>(v >> Policy::FRACTION_BITS);
    }

    Sfix& operator=(const Sfix& other) { value = other.value; return *this; }
    Sfix operator-(const Sfix& other) const { return FromRaw(value - other.value); }
    Sfix operator*(const Sfix& other) const {
        Value a = value, b = other.value;
        Value ah = a >> 32, bh = b >> 32;
        Value al = a & 0xffffffff, bl = b & 0xffffffff;
        return FromRaw((ah * bh << 32) + ((al * bl) >> 32) + ah * bl + al * bh);
    }
    Sfix& operator+=(const Sfix& other) { value += other.value; return *this; }
    Sfix& operator-=(const Sfix& other) { value -= other.value; return *this; }

    Value value;
};

}  // namespace Eva
}  // namespace XG
