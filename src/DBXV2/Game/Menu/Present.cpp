#include "Game/Menu/Present.h"
#include "Game/System/UserLog.h"

namespace XG {
namespace Game {
namespace Menu {

Present::~Present() {
    PresentLock();
    g_present_mgr_d110->m_list72f0.Remove(static_cast<PresentListener2*>(this));
    PresentUnlock();

    vf03();

    PresentLock();
    g_present_mgr_d110->m_list7620.Remove(static_cast<PresentListener1*>(this));
    PresentUnlock();

    Func66DBD0();
    Func2C7810();

    if (m_obj220 != nullptr) {
        delete m_obj220;
        m_obj220 = nullptr;
    }
    if (m_obj228 != nullptr) {
        delete m_obj228;
        m_obj228 = nullptr;
    }
    if (m_obj218 != nullptr) {
        delete m_obj218;
        m_obj218 = nullptr;
    }
    if (m_obj230 != nullptr) {
        delete m_obj230;
        m_obj230 = nullptr;
    }
    if (m_sub238 != nullptr) {
        delete m_sub238;
        m_sub238 = nullptr;
    }
}


class PresentScreen {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06(); virtual void vf07();
    virtual void vf08(); virtual void vf09(); virtual void vf10(); virtual void vf11();
    virtual void vf12();
    virtual void vf13();  // [13]
};
PresentScreen* sub_1402d6fc0();
void nt_save_flags_and_unlocks_140855E40(unsigned short a, unsigned short b, unsigned short c);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, unsigned __int64 second);

void Present::vf11(Eva::EmDrawContext* ctx) {
    if (m_obj220 != nullptr) m_obj220->Draw(ctx);
    if (m_obj230 != nullptr) {
        m_obj230->Draw(ctx);
    } else {
        OggyBase::vf11(ctx);
    }
    if (m_obj218 != nullptr) m_obj218->Draw(ctx);
    if (m_obj228 != nullptr) m_obj228->Draw(ctx);
}

void sub_1402c82a0(Common::OggyBase* self, int index, int value);
void sub_1402aaf50(wchar_t* dst, int count, const void* src, int size);

void Present::vf14(const OggyEventPrefix* event) {
    if (event->value_count < 1 || event->value_type != 4) {
        return;
    }
    int sel = static_cast<int>(event->first_number);
    if (sel < 0) {
        Func66D830(4, 0);
        sub_1402c82a0(this, 0x6f, 2);
        return;
    }
    Func66D830(4, 1);
    m_sel = sel;
    switch (m_mode) {
    case 0:
        Func593790(0, sel);
        break;
    case 1:
        Func5936F0(1, sel);
        break;
    case 2:
    case 3:
        m_state = 0x11;
        break;
    case 4:
        Func593810(4, sel);
        break;
    case 5: {
        m_detail.Set(&m_arr9e40[sel]);
        wchar_t text[0x11] = {};
        sub_1402aaf50(text, 0x11, m_detail.GetText(1), 0x22);
        m_sub400.Assign(text, wcslen(text));
        m_sub_state = 4;
        sub_1402c82a0(this, 0x6f, 1);
        break;
    }
    case 6:
        return;
    }
}

void Present::vf15() {
    switch (m_mode) {
    case 0:
        m_state = 0x22;
        break;
    case 2:
    case 3:
        m_sub_state = 1;
        break;
    case 1:
    case 4:
        m_sub_state = 0;
        break;
    case 5:
    case 6:
        m_sub_state = 4;
        break;
    }
}

// GUESS: gift detail built from a received item and sent to the gift service.
struct PresentGiftView {
    unsigned char m_data[0xa0];
};
struct PresentGiftInfo {
    void Init(const void* source);           // sub_14071e740
    void Export(PresentGiftView* view);      // sub_140723f20
    unsigned char m_data[0xd0];
};
struct PresentGiftService {
    void Send(PresentGiftView* view);  // sub_14077a7e0
};
PresentGiftService* sub_14077a750();
void sub_1402c8340(Common::OggyBase* self, int index, const wchar_t* text);

void Present::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) {
        return;
    }
    const EventNumbersPrefix* numbers = reinterpret_cast<const EventNumbersPrefix*>(event);
    int id = static_cast<int>(event->first_number);
    int value = static_cast<int>(numbers->second_number);
    switch (id) {
    case 2:
        if (static_cast<unsigned int>(m_state - 0x22) <= 1) break;
        m_page = 0;
        m_first = 0;
        Func593FD0(m_sub_state);
        break;
    case 4:
        m_first = value;
        Func593FD0(m_mode);
        break;
    case 5: {
        int prev = m_page / 2;
        m_page = value;
        int cur = value / 2;
        if (m_mode == 5) {
            Func593A50(m_page);
            m_obj220->Func56490(0x4d, 0, 0);
            Func593A50(m_page);
            sub_1402c82a0(this, 0, 5);
            sub_1402c82a0(this, 0x5a, m_unk248);
            for (int i = 0; i < 10; i++) {
                PresentItemE8& item = m_arr9e40[static_cast<unsigned int>(m_first + i)];
                sub_1402c8340(this, 0x5b + i, item.m_name.c_str());
                sub_1402c82a0(this, 0x65 + i, item.m_key.count);
            }
            m_mode = 5;
        } else if (m_mode == 2 || m_mode == 3) {
            if (prev != cur) m_state = 9;
        }
        break;
    }
    case 6:
        m_sel = value;
        if (value != -1) {
            ShowMessage(0x1a, 2, sub_14066d170(this, L"PLE_DLG_02_000", 0, 0));
        } else {
            sub_1402c82a0(this, 0x6f, 1);
            m_sub_state = 1;
            Func593FD0(1);
        }
        break;
    case 7:
        m_selected_key = m_arr9e40[value].m_key;
        m_state = 0xf;
        break;
    case 8: {
        PresentGiftInfo info;
        info.Init(m_arr480[value].m_gift08);
        PresentGiftView view;
        info.Export(&view);
        sub_14077a750()->Send(&view);
        sub_1402c82a0(this, 0x6f, 2);
        break;
    }
    case 9:
        m_unk214 = value;
        break;
    case 10:
        if (static_cast<unsigned int>(m_mode - 2) <= 1) {
            const wchar_t* key = L"";
            switch (value) {
            case 0:
                key = L"PLE_DLG_03_001";
                break;
            case 1:
                key = L"PLE_DLG_03_002";
                break;
            }
            ShowMessage(0xb, 1, sub_14066d170(this, key, 0, 0));
        }
        break;
    }
}

void Present::OnCount(unsigned short received, unsigned short total) {
    m_busy = 0;
    m_received = total;
    if (m_received > 100) m_received = 100;
    m_total = received;
    PresentLockGuard lock;
    g_present_mgr_d110->m_list7620.Remove(static_cast<PresentListener1*>(this));
}

void Present::OnReceive(int result) {
    m_received_ok = result == 0;
    if (result == 0) {
        nt_save_flags_and_unlocks_140855E40(m_log250, m_log252, m_log256);
        System::UserLog::Send(0xb, 3, (m_log250 << 16) | m_log252, m_log256);
        sub_1402d6fc0()->vf13();
    }
    m_busy = 0;
    m_result = result;
    PresentLockGuard lock;
    g_present_mgr_d110->m_list7620.Remove(static_cast<PresentListener1*>(this));
}

void Present::OnList(int result, const PresentList* list) {
    if (!list->empty()) {
        sub_1402d6fc0()->vf13();
        m_busy = 0;
    } else {
        m_busy = 0;
        ShowMessage(7, 1, sub_14066d170(this, L"PLE_DLG_02_002", 0, 0));
    }
    PresentLockGuard lock;
    g_present_mgr_d110->m_list7620.Remove(static_cast<PresentListener1*>(this));
}

void Present::OnCancel() {
    if (m_state == 0x21) m_busy = 0;
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
