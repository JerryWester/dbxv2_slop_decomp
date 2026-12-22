#pragma once
// XG::Singleton<T>: T registers itself on construction. Matches the
// instantiations in render_pass (??0/??1/GetInstancePtr/Instance).
namespace XG {

template <class T>
class Singleton {
public:
    Singleton() { Instance() = static_cast<T*>(this); }
    virtual ~Singleton() { Instance() = nullptr; }
    static T* GetInstancePtr() { return Instance(); }

private:
    // Neither DLL exports copy members of any instantiation.
    Singleton(const Singleton&) = delete;
    Singleton& operator=(const Singleton&) = delete;

    static T*& Instance() {
        static T* instance;
        return instance;
    }
};

}  // namespace XG
