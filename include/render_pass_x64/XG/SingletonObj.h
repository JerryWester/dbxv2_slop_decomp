#pragma once
// XG::SingletonObj<T>: owns one singleton object so a list of them can be torn
// down in reverse order through SingletonObjBase.
#include <vector>

namespace XG {

class SingletonObjBase {
public:
    virtual ~SingletonObjBase() {}
};

template <class T>
class SingletonObj : public SingletonObjBase {
public:
    explicit SingletonObj(T* obj) : m_obj(obj) {}
    virtual ~SingletonObj() {
        if (m_obj) {
            delete m_obj;
            m_obj = nullptr;
        }
    }

private:
    T* m_obj;
};

// GUESS: name. Owns the objects in the list. The constructor reserves the
// capacity and the destructor deletes the objects from last to first: the
// unwind table of its users puts the whole loop in a noexcept region.
class SingletonObjList {
public:
    explicit SingletonObjList(size_t capacity) { m_list.reserve(capacity); }
    ~SingletonObjList() {
        for (int i = static_cast<int>(m_list.size()) - 1; i >= 0; --i) {
            if (SingletonObjBase* obj = m_list.at(i)) {
                delete obj;
                m_list.at(i) = nullptr;
            }
        }
    }
    void push_back(SingletonObjBase* obj) { m_list.push_back(obj); }

private:
    std::vector<SingletonObjBase*> m_list;
};

}  // namespace XG
