#pragma once
// XG::NonCopyable<T>: a base that forbids copy construction. render_pass
// emits its ctor and dtor for CommonSceneShadow (both empty).
namespace XG {

template <class T>
class NonCopyable {
protected:
    NonCopyable() {}
    ~NonCopyable() {}

private:
    NonCopyable(const NonCopyable&);
};

}  // namespace XG
