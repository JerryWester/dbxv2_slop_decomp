#pragma once
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Lobby {

// The base in RTTI; the first user makes the object.
template <class T>
class CSingleton {
public:
    virtual ~CSingleton() {}
    static T* GetInstance() {
        if (s_instance == nullptr) {
            s_instance = new (nullptr, -1, nullptr) T();
        }
        return s_instance;
    }

    // GUESS: name. Replaces the object there is.
    static void CreateInstance() {
        if (s_instance != nullptr) {
            delete s_instance;
            s_instance = nullptr;
        }
        s_instance = new (nullptr, -1, nullptr) T();
    }

    static bool HasInstance() { return s_instance != nullptr; }  // GUESS: name

    static T* s_instance;
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
