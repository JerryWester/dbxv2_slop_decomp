#include "XG/Heap.h"
#include "Game/Menu/StampList.h"
#include "Game/Menu/Kokuzouko.h"
#include "Game/PhotoData.h"
#include "ao/Account.h"
#include "Drv/Action.h"
#include "Drv/ActionMap.h"
#include "Drv/Drv.h"
#include "Eva/EmTexture.h"
#include "Eva/EmTextureContainer.h"
#include <cwchar>
#include <string>
#include <vector>

// Drv.h pulls in <objbase.h>, which defines this as struct.
#undef interface

namespace XG { namespace Game { namespace Menu {
// GUESS: names. Store request record filled by sub_140789a70, as in DBStpExpend.
struct StampStoreRequestItem {
    std::string name;  // +0x00
    int value;         // +0x20
};
struct StampStoreRequest {
    int kind;                                  // +0x00
    std::string text08;                        // +0x08
    std::string text28;                        // +0x28
    std::vector<StampStoreRequestItem> items;  // +0x48
};

}}}  // namespace XG::Game::Menu

// Retail calls the out-of-line destructor in StateStorePurchase.
extern template std::vector<XG::Game::Menu::StampStoreRequestItem>::~vector();

namespace XG { namespace Game { namespace Menu {
// GUESS: names. Store service returned by sub_140788630.
class StampStoreService {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual int vf02() = 0;  // +0x10: request failed
    virtual int vf03() = 0;  // +0x18: result code
    virtual void vf04() = 0; // +0x20: acknowledge the result
    virtual void vf05() = 0;
    virtual int vf06() = 0;  // +0x30
    virtual void vf07() = 0;
    virtual int vf08() = 0;  // +0x40
    virtual int vf09() = 0;  // +0x48
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual int vf17(StampStoreRequest* request) = 0;  // +0x88: submit
    virtual int vf18() = 0;                            // +0x90
    virtual void vf19() = 0;
    virtual void vf20() = 0;
    virtual void vf21() = 0;
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;
    virtual int vf25() = 0;  // +0xc8
    virtual void vf26() = 0;
    virtual void vf27() = 0;
    virtual int vf28() = 0;  // +0xe0: request still pending
};

// GUESS: names. Texture set registered for a movie by index and name.
class StampTextureSet {
public:
    virtual void vf00(unsigned int count) = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03(unsigned int index, const wchar_t* name, void* texture, unsigned int width,
                      unsigned int height) = 0;  // +0x18
};
class StampTextureService {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual void vf14() = 0;
    virtual void vf15() = 0;
    virtual void vf16() = 0;
    virtual StampTextureSet* vf17(int id) = 0;  // +0x88
};

// GUESS: name. Object returned by sub_1402d6fc0; only slot 13 is used here.
class StampNotifier {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;  // [13]
};

// GUESS: names. The stamp tables of PhotoData.
struct StampRecord {
    enum { kLocked = 0, kUnlocked = 2 };
    int id;
    int state;
    unsigned int zeny;
    unsigned int store_currency;
};
struct StampPrice {
    int unknown00;
    int unknown04;
    int zeny;
    int store_currency;
};
// The frame of StateMain, which copies a whole record, only allows 0x48 or 0x50.
struct StampParam {
    unsigned char unknown00[0x10];
    StampPrice price;
    unsigned char unknown20[0x28];
};
struct StampTable {
    unsigned char unknown00[8];
    unsigned int count;
};
// GUESS: name. Purchase record passed to sub_140832030.
struct StampPurchase {
    int kind;
    short unknown04;
    short index;
};
// GUESS: name and size. Save packet filled by sub_1406a7800.
struct StampSavePacket {
    unsigned char data[0x90];
};
struct StampSession;

void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
int sub_1402c7cd0(Common::OggyBase* self, int mask);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c83f0(OggyBase* self, int mask, int enabled);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
int sub_14066d580(OggyBase* self);
int sub_14066d590(OggyBase* self);
int sub_14066d5a0(OggyBase* self);
void sub_14066d620(OggyBase* self, const char* path, int flags);
void sub_14066d7e0(OggyBase* self, int sound);
void sub_14066d850(OggyBase* self, int enabled);
void sub_14066d890(OggyBase* self, int first, int second, int third);
void sub_1407a1740(OggyBase* self);
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);
void sub_1403638f0(int first, int second, int third, int fourth, void* fifth, void* sixth, void* seventh,
                   float eighth, int ninth, int tenth, int eleventh);
int sub_1402b93e0();                     // pad button that confirms
int sub_1402b93c0();                     // pad button that cancels
int sub_1402ed9e0(unsigned int key);     // key triggered
int sub_1402eef80(unsigned int button);  // pad button triggered
int sub_1402ef020(unsigned int button);  // pad button triggered or repeated

int sub_140788790();  // store service exists
StampStoreService* sub_140788630();
int sub_140619700();
void sub_14061a420();
int sub_14061a4d0();
void sub_140789a70(StampStoreRequest* request, int kind, int count, int item);
StampTextureService* sub_140790710();
StampNotifier* sub_1402d6fc0();

StampRecord* sub_1407b3270(PhotoData* data, int index);
int sub_1407b32c0(PhotoData* data);  // every stamp is unlocked
void sub_1407b35b0(PhotoData* data);
StampParam* sub_1407a0c80(const StampTable* table, int index);
unsigned short* sub_1407a0cf0(const StampTable* table, int index);

void* sub_14004b9b0(void* system);
void sub_140832030(void* state, int price, const StampPurchase* item);
unsigned int sub_140832700(void* state);  // current Zeny
unsigned int sub_1408327b0(void* state);  // current store currency
void sub_1406a3b90();
void sub_1406a3f20();
void sub_1406a7800(StampSavePacket* packet, int kind, int index);
void sub_140733c90(StampSession* session, const StampSavePacket* packet);
void sub_140733cf0(StampSession* session, int value);

void sub_1407af070(PhotoShop* shop, const wchar_t* title, int number);
// GUESS: argument names; the last nine are always -1 here.
void sub_1407aec00(PhotoShop* shop, int first, int second, int third, int fourth, int price, int sixth, int mode,
                   int a8, int a9, int a10, int a11, int a12, int a13, int a14, int a15, int a16);

extern void* g_141568310;  // save data system
extern StampSession* g_14158d110;

namespace {
// Not for the arguments of a call: there it changes the order of evaluation.
inline const StampTable* GetStampTable() {
    return static_cast<const StampTable*>(PhotoData::GetInstancePtr()->GetStamps());
}

const wchar_t* s_texture_name = L"STAMP_LIST_%d";
const char* s_files[2] = {"data/ui/iggy/photo/STAMP_LIST.iggy", "data/ui/iggy/photo/STAMP_LIST.iggytex"};
const char* s_action_map = "StampList";
const char* s_action_names[8] = {"UP_DOWN", "LEFT_RIGHT", "A", "B", "UP", "DOWN", "LEFT", "RIGHT"};
// Entries 2 and 3 follow the confirm and cancel buttons of the system.
int s_action_buttons[8] = {-1, -1, 0x10000, 0x20000, 0x1000, 0x2000, 0x4000, 0x8000};
const Drv::ActionType kActionTypes[8] = {Drv::ActionType(3), Drv::ActionType(2)};

// GUESS: name. 32-byte argument of a movie function.
struct StampUiValue {
    int type;
    int unknown04;
    void* unknown08;
    union {
        double number;
        const wchar_t* text;
    };
    int length;
};
static_assert(sizeof(StampUiValue) == 0x20, "UI value size");

inline void CallMovie(Common::OggyUiPrefix* ui, std::uintptr_t function) {
    ui->interface->set_member(ui, function, nullptr, 0, nullptr);
}

struct StampSaveReference {
    StampSaveReference() { sub_1406a3b90(); }
    ~StampSaveReference() { sub_1406a3f20(); }
};
}  // namespace

inline int StampList::GetLastScroll() const {
    return static_cast<int>(m_count / kColumns) - kVisibleRows + (m_count % kColumns != 0 ? 1 : 0);
}

StampList::StampList()
    : OggyBaseSe(2, 0), m_init_online_setting(0), m_init_scroll_bar(0), m_move_scroll_bar(0), m_set_matrix_texture(0),
      m_put_matrix_texture(0), m_remove_matrix_texture(0), m_unlock_stamp(0), m_cursor_visible(0), m_cursor_move(0),
      m_start(0), m_end(0), m_set_stamp_num(0), m_actions(), m_pad(-1), m_cursor(0), m_scroll(0), m_count(0),
      m_decided(0), m_cancelled(0), m_shop(nullptr), m_zeny(nullptr), m_select(nullptr), m_currency(kNoCurrency),
      m_dialog(nullptr), m_store_busy(0), m_online(0) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, std::string(s_files[i]).c_str(), 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    sub_14066d620(this, "data/msg/photo_text", 1);
    OggyBase::vf05();
    Battle::RequestCharacterFiles(&m_char_files);
    m_state = &StampList::StateLoad;
    s_action_buttons[2] = sub_1402b93e0();
    s_action_buttons[3] = sub_1402b93c0();
    Drv::CreateActionMap(s_action_map);
    BindPad(ao::Account::GetInstance()->GetUserId());
    sub_140790710()->vf17(0x11)->vf00(0);
}

inline StampList::~StampList() {
    Drv::DeleteActionMap(s_action_map);
    if (m_zeny != nullptr) {
        delete m_zeny;
        m_zeny = nullptr;
    }
    if (m_shop != nullptr) {
        delete m_shop;
        m_shop = nullptr;
    }
    if (m_select != nullptr) {
        delete m_select;
        m_select = nullptr;
    }
    if (m_dialog != nullptr) {
        delete m_dialog;
        m_dialog = nullptr;
    }
    Battle::ReleaseCharacterFiles(&m_char_files);
}

void StampList::vf11(Eva::EmDrawContext* ctx) {
    if (!sub_1402c7cd0(this, 1)) {
        return;
    }
    OggyBase::vf11(ctx);
    if (m_shop != nullptr) {
        m_shop->vf11(ctx);
    }
    if (m_dialog != nullptr) {
        m_dialog->vf11(ctx);
    }
    if (!sub_1407b32c0(PhotoData::GetInstancePtr())) {
        if (m_select != nullptr) {
            m_select->vf11(ctx);
        }
        if (m_zeny != nullptr) {
            m_zeny->vf11(ctx);
        }
    }
}

void StampList::Show(int visible) {
    sub_1402c83f0(this, 1, visible);
    if (visible == 1) {
        m_online = sub_140619700();
        if (m_ui40 != nullptr) {
            StampUiValue online;
            online.type = 4;
            online.number = m_online;
            m_ui40->interface->set_member(m_ui40, m_init_online_setting, nullptr, 1, &online);
            {
                StampUiValue value;
                value.type = 4;
                value.number = m_count;
                m_ui40->interface->set_member(m_ui40, m_init_scroll_bar, nullptr, 1, &value);
            }
            UpdateStamps();
            {
                StampUiValue value;
                value.type = 4;
                value.number = m_cursor;
                m_ui40->interface->set_member(m_ui40, m_cursor_move, nullptr, 1, &value);
            }
            CallMovie(m_ui40, m_start);
            CallMovie(m_ui40, m_cursor_visible);
        }
        if (m_zeny != nullptr) {
            delete m_zeny;
            m_zeny = nullptr;
            const int second = !m_online ? kNoCurrency : kStoreCurrency;
            m_zeny = XG_NEW CSZenyWindow(1, kZeny, second);
        }
    }
    m_decided = 0;
    m_cancelled = 0;
    if (sub_140788790() && sub_140788630()->vf06()) {
        sub_140788630()->vf04();
        m_store_busy = sub_140788630()->vf08();
    }
    if (m_dialog != nullptr) {
        delete m_dialog;
        m_dialog = nullptr;
    }
    if (m_shop != nullptr) {
        delete m_shop;
        m_shop = nullptr;
        m_state = &StampList::StateMain;
    }
    if (m_store_busy && m_ui40 != nullptr) {
        if (m_online) {
            m_state = &StampList::StateSyncStore;
        } else {
            ShowMessage(0x10);
        }
    }
}

void StampList::vf09(float elapsed) {
    if (!sub_1402c7cd0(this, 1) || sub_14066d5a0(this)) {
        return;
    }
    const int pad = ao::Account::GetInstance()->GetUserId();
    if (m_pad != pad) {
        BindPad(pad);
    }
    if (m_state != nullptr) {
        (this->*m_state)(elapsed);
    }
    OggyBase::vf09(elapsed);
}

int StampList::GetSelectedId() {
    const StampRecord* record = sub_1407b3270(PhotoData::GetInstancePtr(), GetIndex());
    return record != nullptr ? record->id : -1;
}

void StampList::BindPad(int pad) {
    Drv::DeleteActionMap(s_action_map);
    Drv::IActionMap& map = Drv::CreateActionMap(s_action_map);
    for (int i = 0; i < kActionCount; ++i) {
        Drv::IAction* action = &map.Create(s_action_names[i]);
        const int button = s_action_buttons[i];
        const Drv::ActionType type = kActionTypes[i];
        m_actions[i] = action;
        m_actions[i]->BindKey(type, pad, button);
    }
    m_pad = pad;
}

void StampList::Select(int index) {
    if (m_count == 0) {
        const StampTable* table = GetStampTable();
        if (table != nullptr) {
            m_count = table->count;
        }
    }
    const int last = GetLastScroll();
    int row = (index - (kVisibleCount - kColumns)) / kColumns;
    row = row <= 0 ? 0 : row;
    m_scroll = last >= row ? row : last;
    m_cursor = index - m_scroll * kColumns;
    if (m_ui40 != nullptr) {
        StampUiValue value;
        value.type = 4;
        value.number = m_cursor;
        m_ui40->interface->set_member(m_ui40, m_cursor_move, nullptr, 1, &value);
        UpdateStamps();
    }
}

int StampList::ScrollRow(int down) {
    int wrapped = 0;
    const int last = GetLastScroll();
    if (down) {
        ++m_scroll;
        if (last < m_scroll) {
            m_scroll = 0;
            wrapped = 1;
        }
    } else {
        --m_scroll;
        if (m_scroll < 0) {
            m_scroll = last;
            wrapped = 1;
        }
    }
    StampUiValue value;
    value.type = 4;
    value.number = m_scroll;
    m_ui40->interface->set_member(m_ui40, m_move_scroll_bar, nullptr, 1, &value);
    UpdateStamps();
    return wrapped;
}

void StampList::UpdateStamps() {
    CallMovie(m_ui40, m_remove_matrix_texture);
    for (int i = 0; i < kVisibleCount; ++i) {
        const unsigned int index = i + m_scroll * kColumns;
        const unsigned int count = m_count;
        wchar_t name[0x20];
        const bool exists = index < count;
        if (exists) {
            sub_1402ab5d0(name, 0x20, s_texture_name, index);
        } else {
            sub_1402ab5d0(name, 0x20, s_texture_name, 0);
        }
        StampUiValue values[7];
        values[0].type = 4;
        values[0].number = i;
        values[1].type = 4;
        values[1].number = static_cast<int>(index);
        values[2].type = 6;
        values[2].text = name;
        values[2].length = static_cast<int>(std::wcslen(name));
        values[3].type = 4;
        int locked = 0;
        unsigned int zeny = 0;
        unsigned int store_currency = 0;
        const StampRecord* record = sub_1407b3270(PhotoData::GetInstancePtr(), index);
        if (record != nullptr && record->state == StampRecord::kLocked) {
            zeny = record->zeny;
            store_currency = record->store_currency;
            locked = 1;
        }
        values[3].number = locked;
        values[4].type = 4;
        values[4].number = zeny;
        values[5].type = 4;
        values[5].number = store_currency;
        values[6].type = 4;
        values[6].number = exists;
        m_ui40->interface->set_member(m_ui40, m_set_matrix_texture, nullptr, 7, values);
        StampUiValue numbers[3];
        numbers[0].type = 4;
        numbers[0].number = i;
        numbers[1].type = 4;
        numbers[1].number = exists;
        numbers[2].type = 4;
        numbers[2].number = static_cast<int>(index + 1);
        m_ui40->interface->set_member(m_ui40, m_set_stamp_num, nullptr, 3, numbers);
    }
    CallMovie(m_ui40, m_put_matrix_texture);
}

void StampList::ShowMessage(int message) {
    if (m_dialog != nullptr) {
        delete m_dialog;
        m_dialog = nullptr;
    }
    m_currency = kNoCurrency;
    if (sub_140788790()) {
        const int result = sub_140788630()->vf03();
        sub_140788630()->vf04();
        if (message == 0xf) {
            if (result == 1) {
                message = 0x12;
            }
            m_store_busy = sub_140788630()->vf08();
            m_state = &StampList::StateStoreMessage;
        } else {
            m_store_busy = 0;
            m_state = &StampList::StateMessage;
        }
    } else {
        m_state = &StampList::StateMain;
    }
    m_dialog = XG_NEW StpDialog();
    m_dialog->Open(message, 0, 0);
}

void StampList::StateZenyPurchase(float elapsed) {
    int blocked = 0;
    if (m_zeny != nullptr) {
        m_zeny->vf09(elapsed);
        blocked = m_zeny->IsLawDialogOpen();
    }
    sub_14066d850(m_shop, !blocked);
    if (blocked) {
        return;
    }
    m_shop->vf09(elapsed);
    if (!sub_14066d5a0(m_shop)) {
        return;
    }
    if (sub_14066d580(m_shop)) {
        const int index = GetIndex();
        sub_1407b3270(PhotoData::GetInstancePtr(), index)->state = StampRecord::kUnlocked;
        {
            StampUiValue values[2];
            values[0].type = 4;
            values[0].number = m_cursor;
            values[1].type = 4;
            values[1].number = 0.0;
            m_ui40->interface->set_member(m_ui40, m_unlock_stamp, nullptr, 2, values);
        }
        StampPurchase item;
        item.kind = 8;
        item.unknown04 = 0;
        item.index = static_cast<short>(index);
        const int price =
            sub_1407a0c80(static_cast<const StampTable*>(PhotoData::GetInstancePtr()->GetStamps()), index)->price.zeny;
        void* save = sub_14004b9b0(g_141568310);
        sub_140832030(save, price, &item);
        sub_1407b35b0(PhotoData::GetInstancePtr());
        sub_1402d6fc0()->vf13();
        {
            StampSaveReference reference;
            StampSavePacket packet;
            sub_1406a7800(&packet, 0, index);
            sub_140733c90(g_14158d110, &packet);
            sub_140733cf0(g_14158d110, 1);
        }
        sub_1403638f0(0x20, 0xc, -1, 0, nullptr, nullptr, nullptr, -1.0f, 0, 0, 0);
    }
    if (sub_1407b32c0(PhotoData::GetInstancePtr()) == 1) {
        if (m_zeny != nullptr) {
            m_zeny->vf12();
        }
    } else if (m_zeny != nullptr) {
        m_zeny->UpdateAmounts();
    }
    m_currency = kNoCurrency;
    if (m_shop != nullptr) {
        delete m_shop;
        m_shop = nullptr;
    }
    m_state = &StampList::StateMain;
}

void StampList::StateStorePurchase(float elapsed) {
    int blocked = 0;
    if (m_zeny != nullptr) {
        m_zeny->vf09(elapsed);
        blocked = m_zeny->IsLawDialogOpen();
    }
    if (m_shop != nullptr) {
        sub_14066d850(m_shop, !blocked);
    }
    if (blocked) {
        return;
    }
    if (m_shop != nullptr) {
        m_shop->vf09(elapsed);
        if (!sub_14066d5a0(m_shop)) {
            return;
        }
        int requested = 0;
        if (sub_14066d580(m_shop)) {
            const int index = GetIndex();
            const StampTable* table = GetStampTable();
            const unsigned short* item = table != nullptr ? sub_1407a0cf0(table, index) : nullptr;
            if (item == nullptr) {
                ShowMessage(0xf);
                m_currency = kNoCurrency;
                if (m_shop != nullptr) {
                    delete m_shop;
                    m_shop = nullptr;
                }
                return;
            }
            const int id = *item;
            StampStoreRequest request;
            sub_140789a70(&request, 0x66, 1, id);
            if (sub_140788630()->vf17(&request)) {
                requested = 1;
                if (m_dialog != nullptr) {
                    delete m_dialog;
                    m_dialog = nullptr;
                }
                m_dialog = XG_NEW StpDialog();
                m_dialog->Open(2, 0, 0);
                if (m_zeny != nullptr) {
                    sub_14066d850(m_zeny, 0);
                }
            } else {
                ShowMessage(0xf);
            }
        } else {
            m_state = &StampList::StateMain;
        }
        m_currency = kNoCurrency;
        if (m_shop != nullptr) {
            delete m_shop;
            m_shop = nullptr;
        }
        if (!requested) {
            return;
        }
    }
    if (m_dialog != nullptr) {
        m_dialog->vf09(elapsed);
    }
    if (sub_140788630()->vf02()) {
        if (m_dialog != nullptr) {
            delete m_dialog;
            m_dialog = nullptr;
        }
        ShowMessage(0xf);
    }
    if (sub_140788630()->vf28()) {
        return;
    }
    if (sub_140788630()->vf18()) {
        if (m_dialog != nullptr) {
            delete m_dialog;
            m_dialog = nullptr;
        }
        sub_14061a420();
        sub_1407b3270(PhotoData::GetInstancePtr(), GetIndex())->state = StampRecord::kUnlocked;
        {
            StampUiValue values[2];
            values[0].type = 4;
            values[0].number = m_cursor;
            values[1].type = 4;
            values[1].number = 0.0;
            m_ui40->interface->set_member(m_ui40, m_unlock_stamp, nullptr, 2, values);
        }
        sub_1407b35b0(PhotoData::GetInstancePtr());
        sub_1402d6fc0()->vf13();
        m_currency = kNoCurrency;
        sub_1403638f0(0x20, 0xc, -1, 0, nullptr, nullptr, nullptr, -1.0f, 0, 0, 0);
        m_state = &StampList::StateMain;
    }
    if (sub_1407b32c0(PhotoData::GetInstancePtr()) == 1) {
        if (m_zeny != nullptr) {
            m_zeny->vf12();
        }
    } else if (m_zeny != nullptr) {
        m_zeny->UpdateAmounts();
    }
    if (m_zeny != nullptr) {
        sub_14066d850(m_zeny, 1);
    }
}

int StampList::MoveCursor(int direction) {
    do {
        switch (direction) {
        case kLeft:
            --m_cursor;
            if (m_cursor % kColumns == kColumns - 1 || m_cursor < 0) {
                m_cursor += kColumns;
            }
            break;
        case kRight:
            ++m_cursor;
            if (m_cursor % kColumns == 0) {
                m_cursor -= kColumns;
            }
            break;
        case kUp:
            m_cursor -= kColumns;
            if (m_cursor < 0) {
                if (ScrollRow(0)) {
                    m_cursor += kVisibleCount;
                } else {
                    m_cursor += kColumns;
                }
            }
            break;
        case kDown:
            m_cursor += kColumns;
            if (m_cursor > kVisibleCount - 1) {
                if (ScrollRow(1)) {
                    m_cursor -= kVisibleCount;
                } else {
                    m_cursor -= kColumns;
                }
            }
            break;
        }
    } while (GetIndex() >= static_cast<int>(m_count));
    return 1;
}

void StampList::StateLoad(float elapsed) {
    if (!Battle::AreCharacterFilesReady(&m_char_files) || !PhotoData::GetInstancePtr()->AreFilesLoaded()) {
        return;
    }
    if (sub_140788790() && m_store_busy) {
        if (m_dialog == nullptr) {
            m_dialog = XG_NEW StpDialog();
            m_dialog->Open(2, 0, 0);
        } else {
            m_dialog->vf09(elapsed);
        }
        if (sub_140788630()->vf25() && !sub_140788630()->vf02()) {
            return;
        }
    }
    if (m_ui40 == nullptr) {
        if (!OggyBase::vf07()) {
            return;
        }
        m_online = sub_14061a4d0();
        Eva::EmTextureContainer* container = PhotoData::GetInstancePtr()->GetUnk98();
        OggyBase::vf08(1, -1, 0x11);
        sub_14066d890(this, 4, 0, 0);
        m_init_online_setting = m_ui40->interface->lookup(m_ui40, "stampListInitOnlineSetting");
        m_init_scroll_bar = m_ui40->interface->lookup(m_ui40, "stampListInitScrollBar");
        m_move_scroll_bar = m_ui40->interface->lookup(m_ui40, "stampListMoveScrollBar");
        m_set_matrix_texture = m_ui40->interface->lookup(m_ui40, "stampListSetMatrixTexture");
        m_put_matrix_texture = m_ui40->interface->lookup(m_ui40, "stampListPutMatrixTexture");
        m_remove_matrix_texture = m_ui40->interface->lookup(m_ui40, "stampListRemoveMatrixTexture");
        m_unlock_stamp = m_ui40->interface->lookup(m_ui40, "stampListUnlockStamp");
        m_cursor_visible = m_ui40->interface->lookup(m_ui40, "stampListCursorVisible");
        m_cursor_move = m_ui40->interface->lookup(m_ui40, "stampListCursorMove");
        m_start = m_ui40->interface->lookup(m_ui40, "stampListStart");
        m_end = m_ui40->interface->lookup(m_ui40, "stampListEnd");
        m_set_stamp_num = m_ui40->interface->lookup(m_ui40, "stampListSetStampNum");
        StampTextureSet* textures = sub_140790710()->vf17(0x11);
        const StampTable* table = GetStampTable();
        if (table != nullptr) {
            m_count = table->count;
        }
        textures->vf00(m_count);
        for (unsigned int i = 0; i < m_count; ++i) {
            wchar_t name[0x20];
            sub_1402ab5d0(name, 0x20, s_texture_name, i);
            Eva::EmTexture* texture = container->GetTexture(i);
            unsigned int width = 0;
            unsigned int height = 0;
            texture->GetPixelSize(&width, &height);
            textures->vf03(i, name, texture->GetRawTexture(), width, height);
        }
        StampUiValue online;
        online.type = 4;
        online.number = m_online;
        m_ui40->interface->set_member(m_ui40, m_init_online_setting, nullptr, 1, &online);
        {
            StampUiValue value;
            value.type = 4;
            value.number = m_count;
            m_ui40->interface->set_member(m_ui40, m_init_scroll_bar, nullptr, 1, &value);
        }
        UpdateStamps();
        {
            StampUiValue value;
            value.type = 4;
            value.number = m_cursor;
            m_ui40->interface->set_member(m_ui40, m_cursor_move, nullptr, 1, &value);
        }
        CallMovie(m_ui40, m_start);
        CallMovie(m_ui40, m_cursor_visible);
    }
    if (!sub_1407b32c0(PhotoData::GetInstancePtr())) {
        if (m_zeny == nullptr) {
            const int second = !m_online ? kNoCurrency : kStoreCurrency;
            m_zeny = XG_NEW CSZenyWindow(1, kZeny, second);
        }
        if (!m_online && m_store_busy) {
            ShowMessage(0x10);
            return;
        }
    }
    if (m_dialog != nullptr) {
        delete m_dialog;
        m_dialog = nullptr;
    }
    m_state = &StampList::StateMain;
}

void StampList::StateMain(float elapsed) {
    if (m_zeny != nullptr) {
        m_zeny->vf09(elapsed);
        if (m_zeny->IsLawDialogOpen()) {
            return;
        }
    }
    if ((m_zeny == nullptr || !m_zeny->IsLawDialogOpen()) && m_select == nullptr) {
        int direction = -1;
        if (sub_1402ef020(0x4000) || sub_1402ed9e0(0x1e) || sub_1402ed9e0(0xcb)) {
            direction = kLeft;
        } else if (sub_1402ef020(0x8000) || sub_1402ed9e0(0x20) || sub_1402ed9e0(0xcd)) {
            direction = kRight;
        } else if (sub_1402ef020(0x1000) || sub_1402ed9e0(0x11) || sub_1402ed9e0(0xc8)) {
            direction = kUp;
        } else if (sub_1402ef020(0x2000) || sub_1402ed9e0(0x1f) || sub_1402ed9e0(0xd0)) {
            direction = kDown;
        }
        if (direction >= 0) {
            MoveCursor(direction);
            sub_14066d7e0(this, 3);
            sub_1407a1740(this);
        }
    }
    const int index = GetIndex();
    if (m_select != nullptr) {
        sub_14066d850(m_select, 1);
        m_select->vf09(elapsed);
        if (sub_14066d590(m_select)) {
            const int kind = m_select->GetSelectedKind();
            if (kind == kZeny || kind == kStoreCurrency) {
                m_currency = kind;
            }
            if (m_select != nullptr) {
                delete m_select;
                m_select = nullptr;
            }
        }
    } else if (m_currency != kZeny && m_currency != kStoreCurrency) {
        if ((sub_1402eef80(0x10000) || sub_1402ed9e0(0x1c)) && sub_140619700()) {
            if (sub_1407b3270(PhotoData::GetInstancePtr(), index)->state == StampRecord::kLocked) {
                void* save = sub_14004b9b0(g_141568310);
                const StampParam param =
                    *sub_1407a0c80(static_cast<const StampTable*>(PhotoData::GetInstancePtr()->GetStamps()), index);
                const int zeny = sub_140832700(save);
                const int store_currency = sub_1408327b0(save);
                // low is the price, high tells whether it can be paid.
                ZenySelectRange first;
                first.kind = kZeny;
                first.low = param.price.zeny;
                first.high = param.price.zeny <= zeny;
                ZenySelectRange second;
                second.kind = kStoreCurrency;
                second.low = param.price.store_currency;
                second.high = param.price.store_currency <= store_currency;
                if (!first.high && !second.high) {
                    sub_14066d7e0(this, 2);
                } else {
                    m_select = XG_NEW ZenySelect(1, &first, &second);
                }
            } else {
                sub_14066d7e0(this, 0);
                m_decided = 1;
                CallMovie(m_ui40, m_end);
            }
        } else if (sub_1402eef80(0x10000) || sub_1402ed9e0(0x1c)) {
            if (sub_1407b3270(PhotoData::GetInstancePtr(), index)->state == StampRecord::kLocked) {
                const unsigned int price =
                    sub_1407a0c80(static_cast<const StampTable*>(PhotoData::GetInstancePtr()->GetStamps()), index)
                        ->price.zeny;
                if (price <= sub_140832700(sub_14004b9b0(g_141568310))) {
                    sub_14066d7e0(this, 0);
                    m_shop = XG_NEW PhotoShop(nullptr);
                    sub_1407af070(m_shop, sub_14066d170(this, L"PHO_STP_00_000", 0, 0), index + 1);
                    sub_1407aec00(m_shop, 1, 10, -1, -1,
                                  sub_1407a0c80(static_cast<const StampTable*>(PhotoData::GetInstancePtr()->GetStamps()), index)
                                      ->price.zeny,
                                  1, 1, -1, -1, -1, -1, -1, -1, -1, -1, -1);
                    m_state = &StampList::StateZenyPurchase;
                } else {
                    sub_14066d7e0(this, 2);
                }
            } else {
                sub_14066d7e0(this, 0);
                m_decided = 1;
                CallMovie(m_ui40, m_end);
            }
        } else if (sub_1402eef80(0x20000) || sub_1402ed9e0(0x0e)) {
            sub_14066d7e0(this, 1);
            m_cancelled = 1;
        }
    } else {
        const wchar_t* title = sub_14066d170(this, L"PHO_STP_00_000", 0, 0);
        const int currency = m_currency;
        const int mode = (currency == kStoreCurrency) + 1;
        m_shop = XG_NEW PhotoShop(nullptr);
        sub_1407af070(m_shop, title, index + 1);
        sub_1407aec00(m_shop, 1, 10, -1, -1,
                      sub_1407a0c80(static_cast<const StampTable*>(PhotoData::GetInstancePtr()->GetStamps()), index)->price.zeny, 1,
                      mode, -1, -1, -1, -1, -1, -1, -1, -1, -1);
        if (currency != kStoreCurrency) {
            m_state = &StampList::StateZenyPurchase;
        } else {
            m_state = &StampList::StateStorePurchase;
        }
    }
    if (m_cancelled) {
        if (m_select != nullptr) {
            delete m_select;
            m_select = nullptr;
        }
    }
}

void StampList::StateSyncStore(float elapsed) {
    if (m_dialog == nullptr) {
        if (m_store_busy) {
            m_dialog = XG_NEW StpDialog();
            m_dialog->Open(2, 0, 0);
        }
    } else {
        m_dialog->vf09(elapsed);
    }
    if (sub_140788790() && sub_140788630()->vf06()) {
        if (sub_140788630()->vf02()) {
            sub_140788630()->vf04();
        } else if (sub_140788630()->vf25()) {
            return;
        }
        if (sub_140788630()->vf09()) {
            sub_14061a4d0();
        }
        if (m_zeny != nullptr) {
            m_zeny->UpdateAmounts();
        }
        if (m_dialog != nullptr) {
            delete m_dialog;
            m_dialog = nullptr;
        }
    } else {
        m_store_busy = 0;
        m_online = 0;
    }
    if (!sub_140619700()) {
        m_cancelled = 1;
    }
    m_state = &StampList::StateMain;
}

void StampList::StateMessage(float elapsed) {
    if (m_dialog != nullptr) {
        m_dialog->vf09(elapsed);
        if (!sub_14066d5a0(m_dialog)) {
            return;
        }
        if (m_dialog != nullptr) {
            delete m_dialog;
            m_dialog = nullptr;
        }
    }
    m_state = &StampList::StateMain;
}

void StampList::StateStoreMessage(float elapsed) {
    if (m_dialog != nullptr) {
        m_dialog->vf09(elapsed);
        if (!sub_14066d5a0(m_dialog)) {
            return;
        }
        if (m_dialog != nullptr) {
            delete m_dialog;
            m_dialog = nullptr;
        }
    }
    m_state = &StampList::StateSyncStore;
}
}}}  // namespace XG::Game::Menu
