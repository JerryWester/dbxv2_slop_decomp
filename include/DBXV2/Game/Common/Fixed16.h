#pragma once

namespace XG {
namespace Game {
namespace Common {

// GUESS: name. A number in 16.16 fixed point, mostly a count of
// frames (-1: none).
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
    operator int() const { return m_raw; }
    // For a count of frames.
    float ToSeconds() const {
        return static_cast<float>(m_raw >> 16) * (1.0f / 60.0f) +
               static_cast<float>(static_cast<unsigned short>(m_raw)) * (1.0f / (60.0f * 65536.0f));
    }

    int m_raw;
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
