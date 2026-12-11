#include "Game/Menu/Main.h"

__declspec(dllimport) void* operator new(unsigned __int64 size, const char* name, int line, const char* file);
__declspec(dllimport) void operator delete(void* p, const char* name, int line, const char* file);

namespace std {
extern template void vector<XG::Game::Menu::MenuSub5B0*>::_Tidy();
}

namespace XG {
namespace Game {
namespace Menu {

Main::Main()
    : m_unk20(nullptr),
      m_unk28(0),
      m_unk2c(0),
      m_unk30(0),
      m_unk34(1),
      m_unk38(0),
      m_unk3c(0),
      m_unk40(0),
      m_unk48(nullptr),
      m_unk50(nullptr),
      m_unk58(nullptr),
      m_unk60(0),
      m_unk68(nullptr),
      m_unk70(nullptr),
      m_unk78(nullptr),
      m_unk80(nullptr),
      m_unk88(nullptr),
      m_unk90(nullptr),
      m_unk98(nullptr),
      m_unka0(nullptr),
      m_unka8(nullptr),
      m_unkb0(nullptr),
      m_unkb8(60.0f),
      m_unkbc(0),
      m_unkc0(nullptr),
      m_unkc8(0),
      m_unk180(nullptr),
      m_chara_files188(1),
      m_unk5c8(0),
      m_unk5d0(nullptr),
      m_unk5d8(nullptr),
      m_sub5e0(nullptr),
      m_obj5e8(nullptr),
      m_listener5f0(nullptr),
      m_listener5f8(nullptr),
      m_vec600(Eva::EmMathConst::vZero),
      m_vec610(Eva::EmMathConst::vZero),
      m_unk620(nullptr),
      m_unk628(nullptr),
      m_sub630(nullptr),
      m_chara_files638(2),
      m_ref658(nullptr),
      m_ref660(nullptr),
      m_unk668(nullptr),
      m_monitor(0) {
    m_vec5b0.reserve(10);
    if (m_sub5e0 == nullptr) {
        m_sub5e0 = new (nullptr, -1, nullptr) MenuSub5E0();
    }
}

Main::~Main() {
    if (m_sub5e0 != nullptr) {
        delete m_sub5e0;
        m_sub5e0 = nullptr;
    }

    if (m_listener5f0 != nullptr) {
        Remove(m_listener5f0);
        m_listener5f0 = nullptr;
    }
    if (m_listener5f8 != nullptr) {
        Remove(m_listener5f8);
        m_listener5f8 = nullptr;
    }

    if (m_obj5e8 != nullptr) {
        m_obj5e8->Finalize();
    }
    m_unk2c = 0;
    if (m_obj5e8 != nullptr) {
        delete m_obj5e8;
        m_obj5e8 = nullptr;
    }

    for (unsigned int i = 0; m_vec5b0.size() > i; ++i) {
        if (m_vec5b0[i] != nullptr) {
            delete m_vec5b0[i];
            m_vec5b0[i] = nullptr;
        }
    }
    m_vec5b0.clear();

    CleanupBootAndCamera();

    if (m_ref660 != nullptr) {
        m_ref660->Release();
    }
    m_ref660 = nullptr;

    if (m_ref658 != nullptr) {
        m_ref658->Release();
    }
    m_ref658 = nullptr;

    Battle::ReleaseCharacterFiles(&m_chara_files638);

    if (m_sub630 != nullptr) {
        delete m_sub630;
        m_sub630 = nullptr;
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
