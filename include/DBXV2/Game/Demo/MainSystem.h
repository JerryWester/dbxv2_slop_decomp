#pragma once
// XG::Game::Demo::MainSystem: the demo (cutscene) system singleton.
// Only the constructor and the deleting destructor are recovered.
#include "XG/Heap.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Demo {

// Owned object at +0x18; its destructor is sub_14037cac0 (0x67f bytes).
struct MainSystemOwned18 {
    ~MainSystemOwned18();
};

class MainSystem : public XG::Singleton<MainSystem> {
public:
    MainSystem();  // 0x1403791b0
    // Only the deleting destructor exists in the image (0x140379220), so the
    // destructor is inline. It releases the owned object when active.
    virtual ~MainSystem() {
        if (m_active08 != 0) {
            if (m_owned18 != nullptr) {
                delete m_owned18;
                m_owned18 = nullptr;
            }
            m_unk0c = 0;
            m_unk10 = 0;
            m_active08 = 0;
            m_unk20 = nullptr;
            m_unk28 = nullptr;
        }
    }

    int m_active08;                // +0x08
    int m_unk0c;                   // +0x0c
    int m_unk10;                   // +0x10
    MainSystemOwned18* m_owned18;  // +0x18
    void* m_unk20;                 // +0x20
    void* m_unk28;                 // +0x28
};
static_assert(sizeof(MainSystem) == 0x30, "observed field extent");

}  // namespace Demo
}  // namespace Game
}  // namespace XG
