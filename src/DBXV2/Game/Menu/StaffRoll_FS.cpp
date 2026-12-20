#include "Game/Menu/StaffRoll_FS.h"
#include "Game/Common/Message/TextDrawManager.h"
#include "Afx/IFramework.h"
#include <cstddef>

namespace XG {
namespace Game {
namespace Menu {

StaffRoll_FS::StaffRoll_FS()
    : m_unk0028(nullptr),
      m_unk0030(nullptr),
      m_unk0038(0),
      m_chara_files(7),
      m_unk0060(nullptr),
      m_unk0068(nullptr),
      m_unk18d0(-1),
      m_unk18d4(-1),
      m_unk18ec(-1),
      m_unk18f0(nullptr),
      m_unk18f8(nullptr),
      m_unk1900(nullptr),
      m_width1908(0.0f),
      m_height190c(0.0f),
      m_unk1910(30.0f),
      m_unk1914(10.0f),
      m_unk1918(1),
      m_unk191c(20.0f),
      m_unk1920(0),
      m_ref1928(nullptr),
      m_obj1930(nullptr),
      m_unk1938(nullptr),
      m_unk1940(nullptr),
      m_unk1948(0),
      m_unk194c(0.0f),
      m_unk1954(-1),
      m_unk1958(-1.0f),
      m_obj1b58(nullptr),
      m_ref1b60(nullptr),
      m_ref1b68(nullptr),
      m_obj1b70(nullptr),
      m_ref1b78(nullptr),
      m_ref1b80(nullptr),
      m_unk1ba0(100),
      m_unk1ba4(-1),
      m_unk1ba8(-1) {
    static_assert(offsetof(StaffRoll_FS, m_sub1960) == 0x1960, "text member offset");
    static_assert(offsetof(StaffRoll_FS, m_obj1b58) == 0x1b58, "next known member");
    static_assert(offsetof(StaffRoll_FS, m_sampler) == 0x1b88, "sampler offset");
    static_assert(offsetof(StaffRoll_FS, m_unk1ba0) == 0x1ba0, "FS tail controls");
    Afx::ScreenInfo info = *Afx::IFramework::GetInstance()->DoGetScreenInfo(0);
    m_width1908 = 640.0f;
    m_height190c = static_cast<float>(info.viewport_height);
    m_unk18d8 = nullptr;
    m_unk18e0 = nullptr;
    m_unk18e8 = 1;
    m_unk194c = 1.0f;
    m_unk1950 = 0;
    m_unk1954 = 1;
}

StaffRoll_FS::~StaffRoll_FS() {
    g_room_sys_81f0->Func364350(0x289);
    m_sampler.Finalize();
    Clear();
    Battle::ReleaseCharacterFiles(&m_chara_files);

    if (m_ref1928 != nullptr) {
        m_ref1928->Release();
        m_ref1928 = nullptr;
    }
    if (m_obj1930 != nullptr) {
        delete m_obj1930;
        m_obj1930 = nullptr;
    }
    if (m_obj1b58 != nullptr) {
        delete m_obj1b58;
        m_obj1b58 = nullptr;
    }
    if (m_ref1b60 != nullptr) {
        m_ref1b60->Release();
        m_ref1b60 = nullptr;
    }
    if (m_ref1b68 != nullptr) {
        m_ref1b68->Release();
        m_ref1b68 = nullptr;
    }
    if (m_obj1b70 != nullptr) {
        delete m_obj1b70;
        m_obj1b70 = nullptr;
    }
    if (m_ref1b78 != nullptr) {
        m_ref1b78->Release();
        m_ref1b78 = nullptr;
    }
    if (m_ref1b80 != nullptr) {
        m_ref1b80->Release();
        m_ref1b80 = nullptr;
    }

    m_sub1960.ResetBuffer();
    m_sub1960.Reset();
    Common::Message::GetSharedTextDrawManager()->UpdateSettings(1, 1);
    StaffCleanup364060(1, 0);
    StaffCleanup364060(0x289, 0);
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
