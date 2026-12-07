#pragma once
// XG::NonCopyable<T>: a base that forbids copy construction. The empty dtor
// is called, never inlined (Uninstantiate calls it), so it is only declared
// here. GUESS: the game defines it where the compiler cannot see it.
namespace XG {

template <class T>
class NonCopyable {
protected:
    NonCopyable() {}
    ~NonCopyable();

private:
    NonCopyable(const NonCopyable&);
};


}  // namespace XG
