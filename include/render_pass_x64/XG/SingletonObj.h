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

// GUESS: name. A vector that reserves its capacity on construction; the
// reserve call sits inside the constructor in the binary.
class SingletonObjList : public std::vector<SingletonObjBase*> {
public:
    explicit SingletonObjList(size_type capacity) { reserve(capacity); }
};

}  // namespace XG
