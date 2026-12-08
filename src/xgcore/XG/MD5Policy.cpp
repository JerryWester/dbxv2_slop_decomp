#include "XG/MD5Policy.h"

#include <algorithm>
#include <cstdint>
#include <cstring>

namespace XG {

namespace {

void compressMD5(std::uint32_t (&state)[4], const unsigned char* block) {
    static const std::uint32_t constants[] = {
        0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
        0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
        0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
        0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
        0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
        0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
        0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
        0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391,
    };
    static const unsigned int shifts[4][4] = {
        {7, 12, 17, 22}, {5, 9, 14, 20}, {4, 11, 16, 23}, {6, 10, 15, 21},
    };

    std::uint32_t words[16];
    for (unsigned int i = 0; i < 16; ++i) {
        const auto* bytes = block + i * 4;
        words[i] = std::uint32_t(bytes[0]) | (std::uint32_t(bytes[1]) << 8) |
                   (std::uint32_t(bytes[2]) << 16) | (std::uint32_t(bytes[3]) << 24);
    }

    std::uint32_t a = state[0], b = state[1], c = state[2], d = state[3];
    for (unsigned int i = 0; i < 64; ++i) {
        const unsigned int round = i / 16;
        unsigned int index;
        std::uint32_t mix;
        switch (round) {
        case 0: mix = (b & c) | (~b & d); index = i; break;
        case 1: mix = (b & d) | (c & ~d); index = (5 * i + 1) % 16; break;
        case 2: mix = b ^ c ^ d; index = (3 * i + 5) % 16; break;
        default: mix = c ^ (b | ~d); index = (7 * i) % 16; break;
        }
        const auto value = a + mix + constants[i] + words[index];
        const auto shift = shifts[round][i % 4];
        a = d;
        d = c;
        c = b;
        b += (value << shift) | (value >> (32 - shift));
    }
    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
}

}  // namespace

void MD5Policy::HashFunction(const HashKeyFragment<const void*>* fragments, unsigned int count,
                             std::array<unsigned char, 16>& digest) {
    std::uint32_t state[4] = {0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476};
    unsigned char block[64];
    std::size_t used = 0;
    std::uint64_t bit_length = 0;
    for (unsigned int i = 0; i < count; ++i) {
        const auto* data = static_cast<const unsigned char*>(fragments[i].data);
        auto remaining = fragments[i].size;
        bit_length += std::uint64_t(remaining) * 8;
        while (remaining) {
            const auto bytes = std::min(remaining, sizeof(block) - used);
            std::memcpy(block + used, data, bytes);
            used += bytes;
            data += bytes;
            remaining -= bytes;
            if (used == sizeof(block)) {
                compressMD5(state, block);
                used = 0;
            }
        }
    }
    block[used++] = 0x80;
    if (used > 56) {
        std::memset(block + used, 0, sizeof(block) - used);
        compressMD5(state, block);
        used = 0;
    }
    std::memset(block + used, 0, 56 - used);
    for (unsigned int i = 0; i < 8; ++i)
        block[56 + i] = static_cast<unsigned char>(bit_length >> (i * 8));
    compressMD5(state, block);

    for (unsigned int i = 0; i < 4; ++i)
        for (unsigned int j = 0; j < 4; ++j)
            digest[i * 4 + j] = static_cast<unsigned char>(state[i] >> (j * 8));
}

}  // namespace XG
