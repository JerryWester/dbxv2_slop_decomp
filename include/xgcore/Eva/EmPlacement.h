#pragma once
#include <cstddef>

// Helpers for classes that keep an object and everything it owns in one
// allocation: CalcHeapSize adds up the parts, the constructor carves them out
// in the same order. Every part starts on a 16-byte boundary. All names here
// are GUESSES.

// Constructs an object in storage the caller owns. There is deliberately no
// matching placement delete: retail's callers have no cleanup for a throwing
// constructor, which they would have with the standard placement form.
struct EmStorage {
    explicit EmStorage(void* p) : memory(p) {}
    void* memory;
};

#pragma warning(disable : 4291)  // no matching operator delete
inline void* operator new(std::size_t, EmStorage storage) noexcept { return storage.memory; }

namespace XG {
namespace Eva {

inline unsigned __int64 alignSize(unsigned __int64 size) { return (size + 0xf) & ~0xfull; }
inline unsigned char* alignPtr(const void* p) {
    return reinterpret_cast<unsigned char*>((reinterpret_cast<unsigned __int64>(p) + 0xf) & ~0xfull);
}

// Adds up the size of an allocation. That this is an object and not a plain
// variable shows in the register order of the CalcHeapSize functions.
class EmHeapSize {
public:
    explicit EmHeapSize(unsigned __int64 size) : m_size(alignSize(size)) {}
    void Add(unsigned __int64 size) { m_size = alignSize(m_size + size); }
    unsigned __int64 Get() const { return m_size; }

private:
    unsigned __int64 m_size;
};

// Walks the parts of an allocation in the order CalcHeapSize added them.
class EmHeapCursor {
public:
    explicit EmHeapCursor(void* p) : m_p(alignPtr(p)) {}
    void Skip(unsigned __int64 size) { m_p = alignPtr(m_p + size); }
    void* Alloc(unsigned __int64 size) {
        void* p = m_p;
        Skip(size);
        return p;
    }
    void* Get() const { return m_p; }

private:
    unsigned char* m_p;
};

}  // namespace Eva
}  // namespace XG
