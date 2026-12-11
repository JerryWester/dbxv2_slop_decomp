#pragma once

namespace XG {
namespace Game {
namespace Corn {

// GUESS: a two-word record at +0x28 whose inline destructor clears the second
// word before the first. Retail stores +0x30 before +0x28 after the destructor
// body; separate scalar fields are always cleared in increasing address order.
struct CTransDataRange {
    unsigned __int64 first;   // +0x00
    unsigned __int64 second;  // +0x08
    ~CTransDataRange() {
        second = 0;
        first = 0;
    }
};

// Partial lifetime ABI. Construction, complete size and scalar meanings are unreviewed.
class CTransDataBuffer {
public:
    virtual ~CTransDataBuffer();

private:
    unsigned __int64 m_unknown08;
    unsigned __int64 m_unknown10;
    // Freed with delete[]: the inlined noexcept operator delete[] gives retail's
    // single __std_terminate EH state around both XG::HeapFree calls.
    unsigned char* m_buffer18;  // delete[] (inlined XG::HeapFree)
    unsigned char* m_buffer20;  // delete[], after m_buffer18
    CTransDataRange m_range28;
};

}  // namespace Corn
}  // namespace Game
}  // namespace XG
