#pragma once

#include <array>
#include <cstddef>

namespace XG {

template<class T>
struct HashKeyFragment {
    T data;
    std::size_t size;
};

struct MD5Policy {
    static void HashFunction(const HashKeyFragment<const void*>* fragments, unsigned int count,
                             std::array<unsigned char, 16>& digest);
};

}  // namespace XG
