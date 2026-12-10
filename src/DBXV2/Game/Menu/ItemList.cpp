#include "Game/Menu/ItemList.h"

namespace XG {
namespace Game {
namespace Menu {

ItemList::~ItemList() {
    if (Func66D5E0(4) != 0) {
        Func2C8420(1, 4);
        Func66DBD0();
    } else {
        Func2C8420(0, 4);
    }

    if (m_obj300 != nullptr) {
        delete m_obj300;
        m_obj300 = nullptr;
    }
    if (m_obj308 != nullptr) {
        delete m_obj308;
        m_obj308 = nullptr;
    }
    if (m_obj310 != nullptr) {
        delete m_obj310;
        m_obj310 = nullptr;
    }
    if (m_sub278 != nullptr) {
        delete m_sub278;
        m_sub278 = nullptr;
    }
    if (m_obj318 != nullptr) {
        delete m_obj318;
        m_obj318 = nullptr;
    }
    if (m_obj320 != nullptr) {
        delete m_obj320;
        m_obj320 = nullptr;
    }
    if (m_obj328 != nullptr) {
        delete m_obj328;
        m_obj328 = nullptr;
    }
    if (m_obj330 != nullptr) {
        delete m_obj330;
        m_obj330 = nullptr;
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
