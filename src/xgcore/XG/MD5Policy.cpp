#include "XG/MD5Policy.h"
#include "XG/Heap.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <functional>

namespace XG {

class MD5BlockReader {
public:
    MD5BlockReader(const HashKeyFragment<const void*>* fragments, unsigned int count);
    ~MD5BlockReader() {
        if (m_buffer) delete[] m_buffer;
        if (m_fragments) delete[] m_fragments;
    }
    const unsigned char* NextBlock();

private:
    struct Fragment {
        const unsigned char* data;
        std::uint64_t begin;
        std::uint64_t end;
    };
    Fragment* m_fragments;
    unsigned int m_count;
    std::uint64_t m_size;
    std::uint64_t m_padded_size;
    unsigned int m_fragment;
    unsigned int m_block;
    unsigned char* m_buffer;
};
static_assert(sizeof(MD5BlockReader) == 0x30, "MD5 reader layout");

MD5BlockReader::MD5BlockReader(const HashKeyFragment<const void*>* fragments, unsigned int count) {
    m_fragments = XG_NEW Fragment[count];
    m_count = count;
    m_fragment = m_block = 0;
    m_buffer = XG_NEW unsigned char[64];
    std::uint64_t offset = 0;
    for (unsigned int i = 0; i < count; ++i) {
        m_fragments[i].data = static_cast<const unsigned char*>(fragments[i].data);
        m_fragments[i].begin = offset;
        offset += fragments[i].size;
        m_fragments[i].end = offset;
    }
    m_size = offset;
    m_padded_size = (offset + 72) & ~std::uint64_t(63);
}

static inline void StoreMD5Word(unsigned char* destination, std::uint32_t word) {
    destination[0] = static_cast<unsigned char>(word);
    destination[1] = static_cast<unsigned char>(word >> 8);
    destination[2] = static_cast<unsigned char>(word >> 16);
    destination[3] = static_cast<unsigned char>(word >> 24);
}

const unsigned char* MD5BlockReader::NextBlock() {
    const unsigned int offset = m_block << 6;
    const std::uint64_t remaining = m_size >= offset ? m_size - offset : 0;
    if (offset >= m_padded_size) return nullptr;
    if (remaining) {
        for (unsigned int i = m_fragment; i < m_count; ++i) {
            if (offset < m_fragments[i].end) {
                m_fragment = i;
                break;
            }
        }
    }
    ++m_block;
    if (remaining && m_fragments[m_fragment].end - offset >= 64)
        return m_fragments[m_fragment].data + (offset - m_fragments[m_fragment].begin);

    std::uint64_t used = 0;
    if (remaining) {
        for (unsigned int i = m_fragment; i < m_count; ++i) {
            const auto& fragment = m_fragments[i];
            const std::uint64_t skip = offset > fragment.begin ? offset - fragment.begin : 0;
            const std::uint64_t bytes = std::min(fragment.end - used - offset, 64 - used);
            std::memcpy(m_buffer + used, fragment.data + skip, bytes);
            used += bytes;
            if (used >= 64) return m_buffer;
        }
    }
    if (offset <= m_size) m_buffer[used++] = 0x80;
    const std::uint64_t padding = 64 - used;
    if (padding) std::memset(m_buffer + used, 0, padding);
    if (padding >= 8) {
        const std::uint32_t length[2] = {
            static_cast<std::uint32_t>(m_size * 8),
            static_cast<std::uint32_t>(m_size >> 29),
        };
        m_buffer[56] = static_cast<unsigned char>(length[0]);
        m_buffer[57] = static_cast<unsigned char>(length[0] >> 8);
        m_buffer[58] = static_cast<unsigned char>(length[0] >> 16);
        m_buffer[59] = static_cast<unsigned char>(length[0] >> 24);
        m_buffer[60] = static_cast<unsigned char>(length[1]);
        m_buffer[61] = static_cast<unsigned char>(length[1] >> 8);
        m_buffer[62] = static_cast<unsigned char>(length[1] >> 16);
        m_buffer[63] = static_cast<unsigned char>(length[1] >> 24);
    }
    return m_buffer;
}

namespace {
const std::uint32_t constants[64] = {
        0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
        0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
        0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
        0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
        0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
        0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
        0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
        0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391,
};
const unsigned int rotations[64] = {
    7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
    5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20,
    4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
    6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21
};
const unsigned int word_indices[64] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
    1, 6, 11, 0, 5, 10, 15, 4, 9, 14, 3, 8, 13, 2, 7, 12,
    5, 8, 11, 14, 1, 4, 7, 10, 13, 0, 3, 6, 9, 12, 15, 2,
    0, 7, 14, 5, 12, 3, 10, 1, 8, 15, 6, 13, 4, 11, 2, 9
};
}  // namespace

void MD5Policy::HashFunction(const HashKeyFragment<const void*>* fragments, unsigned int count,
                             std::array<unsigned char, 16>& digest) {
    MD5BlockReader reader(fragments, count);
    std::uint32_t h0 = 0x67452301, h1 = 0xefcdab89, h2 = 0x98badcfe, h3 = 0x10325476;
    for (const auto* block = reader.NextBlock(); block; block = reader.NextBlock()) {
        std::uint32_t a = h0, b = h1, c = h2, d = h3;
        std::function<std::uint32_t()> rounds[4] = {
            [&b, &c, &d] { return (b & c) | (~b & d); },
            [&b, &c, &d] { return (b & d) | (c & ~d); },
            [&b, &c, &d] { return b ^ c ^ d; },
            [&b, &c, &d] { return c ^ (b | ~d); },
        };
        for (unsigned int i = 0; i < 64; ++i) {
            const std::uint32_t mix = rounds[i / 16]();
            const unsigned char* word_bytes = block + word_indices[i] * 4;
            std::uint32_t word = word_bytes[3];
            word = (word << 8) | word_bytes[2];
            word = (word << 8) | word_bytes[1];
            word = (word << 8) | word_bytes[0];
            const std::uint32_t value = a + mix + word + constants[i];
            const unsigned int shift = rotations[i];
            a = d;
            d = c;
            c = b;
            b += (value << shift) | (value >> (32 - shift));
        }
        h0 += a; h1 += b; h2 += c; h3 += d;
    }
    StoreMD5Word(digest.data(), h0);
    StoreMD5Word(digest.data() + 4, h1);
    StoreMD5Word(digest.data() + 8, h2);
    StoreMD5Word(digest.data() + 12, h3);
}

}  // namespace XG
