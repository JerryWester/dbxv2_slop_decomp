#pragma once

namespace XG {
namespace Game {
namespace Common {

// GUESS: name. A number in 16.16 fixed point, mostly a count of frames.
struct Fixed16 {
    Fixed16() {}
    Fixed16(int raw) : m_raw(raw) {}
    explicit Fixed16(float value) : m_raw(static_cast<int>(value * 65536.0f)) {}

    Fixed16& operator+=(const Fixed16& other) {
        m_raw += other.m_raw;
        return *this;
    }
    Fixed16& operator-=(const Fixed16& other) {
        m_raw -= other.m_raw;
        return *this;
    }

    int m_raw;
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
