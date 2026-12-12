#include "Game/Menu/TitleMenu.h"

extern template void std::list<XG::Game::Menu::TitleSub3A0Elem>::clear() noexcept;

namespace XG {
namespace Game {
namespace Menu {

TitleMenu::~TitleMenu() {
    if (m_obj250 != nullptr) {
        delete m_obj250;
        m_obj250 = nullptr;
    }
    if (m_dialog != nullptr) {
        delete m_dialog;
        m_dialog = nullptr;
    }
    if (m_obj258 != nullptr) {
        delete m_obj258;
        m_obj258 = nullptr;
    }
    if (m_obj260 != nullptr) {
        delete m_obj260;
        m_obj260 = nullptr;
    }

    TitleFunc775F70();
    TitleFunc782740();
    Func66DDD0();

    Battle::ReleaseCharacterFiles(&m_char_files);

    TitleReleaseMsgFile(&m_msg_files[3]);
    TitleReleaseMsgFile(&m_msg_files[2]);
    TitleReleaseMsgFile(&m_msg_files[1]);
    TitleReleaseMsgFile(&m_msg_files[0]);

    if (m_obj480 != nullptr) {
        delete m_obj480;
        m_obj480 = nullptr;
    }
    if (m_obj4a0 != nullptr) {
        delete m_obj4a0;
        m_obj4a0 = nullptr;
    }
}


// GUESS: pad-assignment state at dat_141568158.
struct TitlePadState {
    unsigned char m_pad000[0x8cc];
    int m_unk8cc;
};
// GUESS: the fade service at dat_141568230 (see LobbyMenuFade).
struct TitleFade {
    int GetUserId();          // ICF-folded with ao::CAccount::GetUserId
    int Func2C50D0();         // sub_1402c50d0
    void Func7D760(int arg);  // shared_vfunc_14007D760
};
struct TitleSaveData {
    int Func8326F0();             // sub_1408326f0
    int Func834BE0(int index);    // sub_140834be0: tests bit `index` of the flag words at +0xcc
    // Inline accessor boundary: retail sets up the index argument before the
    // receiver here, which v141 only does through an inline member worker.
    int TestFlag(int index) { return Func834BE0(index); }
};
struct TitleRecord {
    unsigned char type;
    unsigned char unk01;
    unsigned short unk02;
    unsigned short unk04;
    unsigned short unk06;
    void* unk08;
    void* unk10;
    unsigned int unk18;
    unsigned int unk1c;
};
struct TitleRecordSink {
    void Add(TitleRecord* record);  // sub_14083f4f0
};
struct TitleSystem {
    TitleSaveData* GetSaveData();      // shared_vfunc_14004B9B0
    TitleRecordSink* Func828C00();     // sub_140828c00
};
// GUESS: the service returned by sub_140782860.
class TitleOnline {
public:
    virtual void vf00();
    virtual void Start();      // [1]
    virtual int IsRunning();   // [2]
};
class TitleScreen {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06();
    virtual void vf07();       // [7]
    virtual void vf08(); virtual void vf09(); virtual void vf10(); virtual void vf11();
    virtual void vf12();
    virtual void vf13();       // [13]
};
extern TitlePadState* g_title_pad_8158;  // dat_141568158
extern TitleFade* g_title_fade_8230;     // dat_141568230
extern TitleSystem* g_title_sys_8310;    // dat_141568310

int sub_1407829c0();
TitleOnline* sub_140782860();
TitleScreen* sub_1402d6fc0();
int sub_1402ba640(int id);
void sub_14085b6e0(int arg);
void* sub_140736540();
int sub_1402b9ad0();
void sub_1402c82a0(Common::OggyBase* self, int index, int value);

void TitleMenu::vf09(float elapsed) {
    if (!m_flags.active || Func66D5A0()) {
        return;
    }
    if (sub_1407829c0()) {
        if (!sub_140782860()->IsRunning()) {
            sub_140782860()->Start();
        }
    }
    if (m_background) m_background->Update();
    if (m_scene) m_scene->Tick(elapsed);
    OggyBase::vf09(elapsed);
    if (m_proc) (this->*m_proc)(elapsed);
    Func603E30(elapsed);
    if (m_obj250 != nullptr) m_obj250->Update(elapsed);
    if (m_dialog != nullptr) {
        m_dialog->vf09(elapsed);
        m_counter++;
    } else {
        m_counter = 0;
    }
    if (m_obj4a0 != nullptr) m_obj4a0->Update(elapsed);
    if (m_tutorial != nullptr) m_tutorial->Update(elapsed, 0);
    if (m_obj258 != nullptr) m_obj258->Update(elapsed);
    if (m_obj260 != nullptr) m_obj260->Update(elapsed);
    if (m_obj680 != nullptr) m_obj680->Update(elapsed);
    if (m_obj680 == nullptr && g_title_pad_8158->m_unk8cc != 0) {
        Func602980();
        Func602D50();
    }
    TitleFade* fade = g_title_fade_8230;
    if (fade->GetUserId() && fade->Func2C50D0()) {
        fade->Func7D760(0);
    }
    TitleAgentComponent::Update();
}

void TitleMenu::vf11(Eva::EmDrawContext* ctx) {
    if (!m_flags.active) {
        return;
    }
    if (m_background) m_background->Draw();
    if (m_scene) m_scene->DrawBack(ctx);
    OggyBase::vf11(ctx);
    if (m_obj250 != nullptr) m_obj250->Draw(ctx);
    if (m_obj4a0 != nullptr) m_obj4a0->Draw(ctx);
    if (m_tutorial != nullptr) m_tutorial->Draw(ctx);
    if (m_obj260 != nullptr) m_obj260->Draw(ctx);
    if (m_obj258 != nullptr && !m_obj258->IsSuspended()) m_obj258->Draw(ctx);
    if (m_scene) m_scene->DrawFront(ctx);
    if (m_obj680 != nullptr) m_obj680->Draw(ctx);
}

void TitleMenu::vf13(const OggyEventPrefix*) {
    if (m_scene) m_scene->Func5FC920();
}

void TitleMenu::vf14(const OggyEventPrefix* event) {
    if (event->value_count < 1 || event->value_type != 4) {
        return;
    }
    int sel = static_cast<int>(event->first_number);
    if (m_state == 0) {
        m_proc = &TitleMenu::Proc607660;
        m_state = 1;
        return;
    }
    if (m_scene) {
        m_scene->Func5FC970();
        return;
    }
    int unlocked = sub_1402ba640(0x29);
    if (sel >= 2) {
        if (!unlocked) sel++;
        if (sel == 2) {
            m_sel = sel;
            m_proc = &TitleMenu::Proc6099D0;
            m_state = 7;
            if (m_obj260 != nullptr) m_obj260->Func56490(0, 0, 0);
            m_flags.bit3 = 1;
            return;
        }
    }
    if (sel == 1) {
        if (m_obj260 != nullptr) m_obj260->Func56490(0, 0, 0);
        m_proc = &TitleMenu::Proc60AA80;
    } else if (sel == 0) {
        m_sel = sel;
        m_proc = &TitleMenu::Proc6099D0;
        m_state = 7;
        if (m_obj260 != nullptr) m_obj260->Func56490(0, 0, 0);
        sub_14085b6e0(1);
    } else if (sel == 3) {
        if (m_dialog == nullptr) {
            m_dialog = XG_NEW CmnDialog();
        }
        m_dialog->Open(2, m_msg_files[0].ResolveTextW(L"QLOC_LBS_DLG_QUIT_MSG", 0), 1, nullptr,
                       nullptr, 0, -1, -1);
        m_dialog->SetLayer(0x17, 1);
        m_proc = &TitleMenu::Proc60AFB0;
        m_sel = 3;
    } else if (sel == 4) {
        if (m_obj260 != nullptr) m_obj260->Func56490(0, 0, 0);
        m_proc = &TitleMenu::Proc609760;
    } else if (sel == 5) {
        Func66D850(0);
        TitleRecord record;
        record.type = 3;
        record.unk08 = sub_140736540();
        record.unk10 = nullptr;
        record.unk18 = 0;
        record.unk1c = 0;
        record.unk02 = 0;
        record.unk04 = 0;
        record.unk06 = 0;
        record.unk01 = 0;
        g_title_sys_8310->Func828C00()->Add(&record);
        sub_1402d6fc0()->vf13();
        if (m_obj260 != nullptr) m_obj260->Func56490(0, 0, 0);
        m_proc = &TitleMenu::Proc60AF00;
    } else {
        if (m_obj260 != nullptr) m_obj260->Func56490(0, 0, 0);
        m_proc = &TitleMenu::Proc60B7A0;
    }
}

void TitleMenu::vf15(const OggyEventPrefix*) {
    if (m_scene) {
        m_scene->Func5FC920();
        return;
    }
    if (m_state == 5) {
        Func6064D0(0);
        sub_1402c82a0(this, 0, 0);
        if (m_obj260 != nullptr) m_obj260->Func56490(0, 0, 0);
        m_proc = &TitleMenu::Proc6095F0;
    }
}

void TitleMenu::OnSelect(int index) {
    if (m_dialog != nullptr) {
        delete m_dialog;
        m_dialog = nullptr;
    }
    switch (index) {
    case 2: {
        const int menus[4] = {7, 8, 9, 10};
        SetMenu(menus[sub_1402b9ad0()]);
        break;
    }
    case 8:
        m_proc = &TitleMenu::Proc60BB40;
        break;
    case 9:
        if (m_state == 6) {
            m_proc = &TitleMenu::Proc607FF0;
        } else {
            m_proc = &TitleMenu::Proc609A90;
        }
        break;
    default: {
        const int menus[8] = {3, 12, 7, 11, 3, 6, 14, 13};
        int menu = 13;
        if (index <= 7) menu = menus[index];
        SetMenu(menu);
        if (m_state == 6) m_state = 5;
        break;
    }
    }
}

void TitleMenu::OnList(const void* list) {
    if (m_dialog != nullptr) {
        delete m_dialog;
        m_dialog = nullptr;
    }
    m_sub488 = *static_cast<const TitleSub488*>(list);
    m_unk4a8 = g_title_sys_8310->GetSaveData()->Func8326F0();
    if (m_sub488.size() <= 1) {
        m_unk4ac = 0;
        m_proc = &TitleMenu::Proc606EB0;
    } else if (!g_title_sys_8310->GetSaveData()->TestFlag(0x17)) {
        TitleTutorialParam param(0x20b);
        m_tutorial = XG_NEW TitleTutorial(param);
        m_proc = &TitleMenu::Proc60B5D0;
    } else {
        Func6074B0(&m_sub488);
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
