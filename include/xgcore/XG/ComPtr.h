#pragma once

namespace XG {

// COM smart pointer with the semantics (and code) of Microsoft::WRL::ComPtr.
// Member functions that touch T need T complete only where they are used.
template <class T>
class ComPtr {
public:
    ComPtr() : m_ptr(nullptr) {}
    explicit ComPtr(T* ptr) : m_ptr(ptr) {
        if (m_ptr) m_ptr->AddRef();
    }
    ~ComPtr() throw() { InternalRelease(); }

    T* Get() const { return m_ptr; }
    T* operator->() const { return m_ptr; }
    T* const* GetAddressOf() const { return &m_ptr; }
    T** GetAddressOf() { return &m_ptr; }
    T** ReleaseAndGetAddressOf() throw() {
        InternalRelease();
        return &m_ptr;
    }
    void Reset() throw() { InternalRelease(); }
    T* Detach() throw() {
        T* ptr = m_ptr;
        m_ptr = nullptr;
        return ptr;
    }
    ComPtr& operator=(decltype(nullptr)) throw() {
        InternalRelease();
        return *this;
    }
    operator bool() const { return m_ptr != nullptr; }
    long CopyTo(T** out) const throw() {
        if (m_ptr) m_ptr->AddRef();
        *out = m_ptr;
        return 0;
    }

    template <class U>
    long As(ComPtr<U>* p) const throw() {
        return m_ptr->QueryInterface(__uuidof(U), reinterpret_cast<void**>(p->ReleaseAndGetAddressOf()));
    }

private:
    ComPtr(const ComPtr&);
    ComPtr& operator=(const ComPtr&);

    void InternalRelease() throw() {
        T* temp = m_ptr;
        if (temp) {
            m_ptr = nullptr;
            temp->Release();
        }
    }

    T* m_ptr;
};

}  // namespace XG
