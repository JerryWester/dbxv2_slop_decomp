#include "Game/Menu/DBStpExpend.h"
#include "XG/Heap.h"
#include <string>
#include <vector>

namespace XG {
namespace Game {
namespace Menu {

// GUESS: view. Store confirmation dialog (0x3c0 bytes, CmnDialog-derived;
// constructor 0x1405f31c0, deleting destructor 0x1405f3230, vf09 0x1405f3300).
class StpDialog {
public:
    StpDialog();
    virtual ~StpDialog();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09(float delta);
    void Open(int message, int arg1, int arg2);  // sub_1405f3290
    int IsSuspended();                           // Menu::OggyBase sub_14066d5a0
private:
    unsigned char m_data08[0x3b8];
};

// GUESS: names. Store request record filled by sub_140789510.
struct StpRequestItem {
    std::string name;  // +0x00
    int value;         // +0x20
};
struct StpRequest {
    void Set(int kind, int item);  // sub_140789510
    int kind;                            // +0x00
    std::string text08;                  // +0x08
    std::string text28;                  // +0x28
    std::vector<StpRequestItem> items;   // +0x48
};

// GUESS: names. Store service returned by sub_140788630.
class StpService {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual int vf02() = 0;  // +0x10: request failed
    virtual int vf03() = 0;  // +0x18: result code
    virtual void vf04() = 0; // +0x20: acknowledge the result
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
    virtual int vf17(StpRequest* request) = 0;  // +0x88: submit
    virtual void vf18() = 0;
    virtual void vf19() = 0;
    virtual void vf20() = 0;
    virtual void vf21() = 0;
    virtual void vf22() = 0;
    virtual void vf23() = 0;
    virtual void vf24() = 0;
    virtual void vf25() = 0;
    virtual void vf26() = 0;
    virtual void vf27() = 0;
    virtual int vf28() = 0;  // +0xe0: request still pending
};
}  // namespace Menu
}  // namespace Game
}  // namespace XG

// Retail calls the out-of-line destructors (ICF-folded with _Tidy_deallocate
// sub_140020520 and vector _Tidy sub_1404f3da0).
extern template std::basic_string<char>::~basic_string();
extern template std::vector<XG::Game::Menu::StpRequestItem>::~vector();

namespace XG {
namespace Game {
namespace Menu {

int sub_140788790();
StpService* sub_140788630();
void sub_14061a420();

inline DBStpExpend::~DBStpExpend() {
    if (m_dialog48) {
        delete m_dialog48;
        m_dialog48 = nullptr;
    }
}

DBStpExpend::DBStpExpend() : m_dialog48(nullptr), m_result50(0) {
    SetState(nullptr);
}

int DBStpExpend::Start(int item) {
    m_result50 = 1;
    if (sub_140788790()) {
        StpRequest request;
        request.Set(0x69, item);
        if (sub_140788630()->vf17(&request)) {
            if (m_dialog48) {
                delete m_dialog48;
                m_dialog48 = nullptr;
            }
            m_dialog48 = XG_NEW StpDialog();
            m_dialog48->Open(2, 0, 0);
            SetState(&DBStpExpend::StateWait);
            return 1;
        }
    }
    SetState(&DBStpExpend::StateResult);
    return 0;
}

void DBStpExpend::Update(float delta) {
    SingleBase::Update();
    if (m_dialog48) {
        m_dialog48->vf09(delta);
    }
}

void DBStpExpend::StateResult() {
    if (GetPrevCount() == 0) {
        int message = 0x15;
        if (sub_140788790()) {
            int result = sub_140788630()->vf03();
            sub_140788630()->vf04();
            if (result == 1) {
                message = 0x12;
            }
        }
        if (m_dialog48) {
            delete m_dialog48;
            m_dialog48 = nullptr;
        }
        m_dialog48 = XG_NEW StpDialog();
        m_dialog48->Open(message, 0, 0);
    }
    if (m_dialog48 == nullptr || m_dialog48->IsSuspended()) {
        if (m_dialog48) {
            delete m_dialog48;
            m_dialog48 = nullptr;
        }
        m_result50 = 3;
        SetState(nullptr);
    }
}

void DBStpExpend::StateWait() {
    if (!sub_140788790()) {
        SetState(&DBStpExpend::StateResult);
        return;
    }
    if (sub_140788630()->vf02()) {
        SetState(&DBStpExpend::StateResult);
        return;
    }
    if (!sub_140788630()->vf28()) {
        sub_14061a420();
        if (m_dialog48) {
            delete m_dialog48;
            m_dialog48 = nullptr;
        }
        m_result50 = 2;
        Finish();
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
