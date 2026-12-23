#include "XG/Heap.h"
#include "Game/Menu/Logo.h"
#include "Game/Menu/CmnDialog.h"
#include <string>
#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/Pad/CSystem.h"
#include "Game/Menu/Advertise.h"

namespace XG {
namespace Drv { namespace Keybd { __declspec(dllimport) int IsKeyDown(int key); } }

namespace Game {
namespace Common {
float GetFrameDelta();  // 0x1402a70b0
}
namespace Menu {

const char* sub_1402b9940();  // language suffix
void sub_1404e94c0(CmnDialog* dialog);  // asks the movie to close

// Its meaning is open; Logo only asks slot 2 whether to leave out the notice.
class Object140778840 {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual int vf02() = 0;
};
Object140778840* sub_140778840();

extern const char* g_1414bc458;  // "QLOC_SYS_AUTOSAVE_PC"

Logo::Logo() {
    m_file48 = nullptr;
    m_logos60 = nullptr;
    m_isLogosDrawn68 = 0;
    m_dialog70 = nullptr;
    m_isDialogDrawn78 = 0;
    m_isFinished7c = 0;
    SetState(&Logo::StateLoad);
}

Logo::~Logo() {
    if (m_logos60 != nullptr) {
        delete m_logos60;
        m_logos60 = nullptr;
    }
    if (m_dialog70 != nullptr) {
        delete m_dialog70;
        m_dialog70 = nullptr;
    }
    if (m_file48 != nullptr) {
        Common::ReleaseFile(m_file48);
        m_file48 = nullptr;
    }
}

void Logo::Draw(Eva::EmDrawContext* context) {
    if (m_isLogosDrawn68) {
        m_logos60->Draw(context);
        m_isLogosDrawn68 = 0;
    }
    if (m_isDialogDrawn78) {
        m_dialog70->vf11(context);
        m_isDialogDrawn78 = 0;
    }
}

void Logo::StateLoad() {
    if (GetPrevCount() == 0) {
        m_logos60 = new (nullptr, -1, nullptr) Advertise();
        m_dialog70 = new (nullptr, -1, nullptr) CmnDialog();
        std::string path("data/msg/lobby_text_", 20);
        path += sub_1402b9940();
        path += ".msg";
        m_file48 = Common::RequestFile(path.c_str(), 0, 0x80);
    }
    if (m_file48->IsLoaded()) {
        SetState(&Logo::StateLogos);
    }
}

void Logo::StateLogos() {
    m_logos60->Update();
    if (m_logos60->IsFinished()) {
        m_logos60->Release();
        SetState(&Logo::StateNotice);
        return;
    }
    m_isLogosDrawn68 = 1;
}

// The notice stays for at least one second when a pad closes it and for seven
// seconds at most. The key and the decide button close it at once.
void Logo::StateNotice() {
    if (GetPrevCount() == 0) {
        if (sub_140778840()->vf02()) {
            Finish();
            m_isFinished7c = 1;
            return;
        }
        m_message50.Load(m_file48->GetData(), m_file48->GetSize());
        m_dialog70->Open(0, reinterpret_cast<const wchar_t*>(m_message50.ResolveTextA(g_1414bc458, 0)), 0, nullptr, nullptr, 0, -1, -1);
    }
    m_dialog70->vf09(Common::GetFrameDelta());
    m_isDialogDrawn78 = 1;
    if (Drv::Keybd::IsKeyDown(0x1c) || Common::Pad::IsDecidePressed()) {
        sub_1404e94c0(m_dialog70);
        SetState(&Logo::StateClose);
    }
    if (GetElapsed() >= 1000 &&
        (GetElapsed() >= 7000 ||
         Common::Pad::FindPadPressed(Common::Pad::CSystem::GetInstancePtr()->GetDecideButton()) >= 0)) {
        sub_1404e94c0(m_dialog70);
        SetState(&Logo::StateClose);
    }
}

void Logo::StateClose() {
    if (GetElapsed() < 300) {
        m_dialog70->vf09(Common::GetFrameDelta());
        m_isDialogDrawn78 = 1;
        return;
    }
    Finish();
    m_isFinished7c = 1;
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
