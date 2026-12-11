#include "Game/Menu/XV1Kokuzouko.h"

namespace XG {
namespace Game {
namespace Menu {

XV1Kokuzouko::~XV1Kokuzouko() {
    vf03();
    Func66DBD0();
    Func2C7810();

    if (m_sub260 != nullptr) { delete m_sub260; m_sub260 = nullptr; }
    if (m_obj568 != nullptr) { delete m_obj568; m_obj568 = nullptr; }
    if (m_obj560 != nullptr) { delete m_obj560; m_obj560 = nullptr; }
    if (m_obj570 != nullptr) { delete m_obj570; m_obj570 = nullptr; }
    if (m_obj580 != nullptr) { delete m_obj580; m_obj580 = nullptr; }
    if (m_obj588 != nullptr) { delete m_obj588; m_obj588 = nullptr; }
    if (m_obj598 != nullptr) { delete m_obj598; m_obj598 = nullptr; }
    if (m_obj5a0 != nullptr) { delete m_obj5a0; m_obj5a0 = nullptr; }

    KokuzoukoGetSys()->vf04(1);

    std::vector<int> tmp_int;
    m_vec218.swap(tmp_int);
    m_vec230.swap(tmp_int);

    std::vector<KokuzoukoElem90> tmp_90;
    m_vec248.swap(tmp_90);

    Battle::ReleaseCharacterFiles(&m_char_files);
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
