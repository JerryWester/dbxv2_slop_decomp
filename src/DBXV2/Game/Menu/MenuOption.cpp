#include "XG/Heap.h"
#include "Game/Menu/MenuOption.h"

namespace XG {
namespace Game {
namespace Menu {

MenuOption::~MenuOption() {
    if (m_unk290) {
        delete m_unk290;
        m_unk290 = nullptr;
    }
    if (m_unk310) {
        delete m_unk310;
        m_unk310 = nullptr;
    }
    if (m_unk2a8) {
        delete m_unk2a8;
        m_unk2a8 = nullptr;
    }
    if (m_unk2b0) {
        delete m_unk2b0;
        m_unk2b0 = nullptr;
    }
    if (m_unk2b8) {
        delete m_unk2b8;
        m_unk2b8 = nullptr;
    }
    if (m_unk318) {
        delete m_unk318;
        m_unk318 = nullptr;
    }
    if (m_unk2c0) {
        delete m_unk2c0;
        m_unk2c0 = nullptr;
    }
    if (m_unk308) {
        delete m_unk308;
        m_unk308 = nullptr;
    }
    if (m_unk330) {
        delete m_unk330;
        m_unk330 = nullptr;
    }
    m_unk2a0 = nullptr;
}

void MenuOption::vf11(Eva::EmDrawContext* arg) {
    if (m_unk318) {
        m_unk318->vf11(arg);
    }
    m_unk290->vf11(arg);
    if (m_unk2c0) {
        m_unk2c0->vf11(arg);
    }
    if (m_unk2a8) {
        m_unk2a8->vf11(arg);
    }
    if (m_unk2b0) {
        m_unk2b0->vf11(arg);
    }
    if (m_unk2b8) {
        m_unk2b8->vf11(arg);
    }
    if (m_unk310) {
        m_unk310->vf11(arg);
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
