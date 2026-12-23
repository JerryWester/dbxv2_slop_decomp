#pragma once

#include <array>
#include <cstddef>

namespace XG {

template<class T>
struct HashKeyFragment {
    HashKeyFragment() : data(), size(0) {}
    HashKeyFragment(T data_, std::size_t size_) : data(data_), size(size_) {}

    T data;
    std::size_t size;
};

struct MD5Policy {
    static void HashFunction(const HashKeyFragment<const void*>* fragments, unsigned int count,
                             std::array<unsigned char, 16>& digest);
};

}  // namespace XG
