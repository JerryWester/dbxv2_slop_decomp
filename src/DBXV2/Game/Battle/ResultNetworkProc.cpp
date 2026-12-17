// XG::Game::Battle::ResultNetworkProc
#include "Game/Battle/ResultNetworkProc.h"

namespace XG {
namespace Game {
namespace Battle {

// External battle-result network services (borrowed caller ABI views). GUESS: names.
int sub_14078cc40();
void sub_1406a3b90();
void sub_1406a3f20();
void sub_14083ab40();
void sub_14083a910();

struct ResultNetworkResponse {
    int m_val00;
    int m_val04;
    unsigned char m_pad08[0x40];
};
static_assert(sizeof(ResultNetworkResponse) == 0x48, "ResultNetworkResponse size");

class ResultNetworkClient {
public:
#define XG_RNP_SLOT(n) virtual void vf##n() = 0;
    XG_RNP_SLOT(00) XG_RNP_SLOT(01)
    virtual int vf02() = 0;  // +0x10
    XG_RNP_SLOT(03) XG_RNP_SLOT(04)
    virtual int vf05() = 0;  // +0x28
    virtual void vf06() = 0; // +0x30
    XG_RNP_SLOT(07) XG_RNP_SLOT(08) XG_RNP_SLOT(09) XG_RNP_SLOT(10)
    XG_RNP_SLOT(11) XG_RNP_SLOT(12) XG_RNP_SLOT(13) XG_RNP_SLOT(14) XG_RNP_SLOT(15)
    XG_RNP_SLOT(16) XG_RNP_SLOT(17) XG_RNP_SLOT(18) XG_RNP_SLOT(19) XG_RNP_SLOT(20)
    XG_RNP_SLOT(21) XG_RNP_SLOT(22) XG_RNP_SLOT(23) XG_RNP_SLOT(24) XG_RNP_SLOT(25)
    XG_RNP_SLOT(26) XG_RNP_SLOT(27) XG_RNP_SLOT(28) XG_RNP_SLOT(29) XG_RNP_SLOT(30)
    XG_RNP_SLOT(31) XG_RNP_SLOT(32) XG_RNP_SLOT(33) XG_RNP_SLOT(34) XG_RNP_SLOT(35)
    XG_RNP_SLOT(36) XG_RNP_SLOT(37) XG_RNP_SLOT(38) XG_RNP_SLOT(39) XG_RNP_SLOT(40)
    XG_RNP_SLOT(41) XG_RNP_SLOT(42) XG_RNP_SLOT(43) XG_RNP_SLOT(44) XG_RNP_SLOT(45)
    XG_RNP_SLOT(46) XG_RNP_SLOT(47) XG_RNP_SLOT(48) XG_RNP_SLOT(49) XG_RNP_SLOT(50)
    XG_RNP_SLOT(51)
    virtual int vf52(ResultNetworkPayload* payload) = 0;  // +0x1a0
    virtual int vf53() = 0;                               // +0x1a8
    virtual int vf54(ResultNetworkResponse* resp) = 0;    // +0x1b0
#undef XG_RNP_SLOT
};

ResultNetworkClient* sub_14078c720();

struct ResultNetworkBuilder {
    int BuildPayload(ResultNetworkPayload* payload);  // sub_140235140
};

ResultNetworkBuilder* sub_14023fd10();

struct ResultNetworkSession {
    int Func730D10();  // sub_140730d10
};

extern ResultNetworkSession* g_14158d110;

struct ResultNetworkLock {
    ResultNetworkLock() { sub_1406a3b90(); }
    ~ResultNetworkLock() { sub_1406a3f20(); }
};

static __forceinline int TrySendResult(ResultNetworkBuilder* builder) {
    ResultNetworkPayload payload;
    if (builder->BuildPayload(&payload) && sub_14078c720()->vf52(&payload)) {
        return 1;
    }
    return 0;
}

ResultNetworkProc::ResultNetworkProc() : m_flags08(0), m_state0c(0) {}

void ResultNetworkProc::Update() {
    if (m_state0c != 0) {
        if (sub_14078cc40() && sub_14078c720()->vf05()) {
            if (sub_14078c720()->vf02()) {
                m_state0c = 0;
                m_flags08 &= ~7u;
            } else {
                {
                    ResultNetworkLock lock;
                    if (!g_14158d110->Func730D10()) {
                        sub_14078c720()->vf06();
                        m_state0c = 0;
                        m_flags08 &= ~7u;
                        return;
                    }
                }
                switch (m_state0c) {
                case 1: {
                    ResultNetworkBuilder* builder = sub_14023fd10();
                    if (builder != nullptr) {
                        if (TrySendResult(builder)) {
                            m_flags08 |= 1;
                            m_state0c = 2;
                        }
                    }
                    break;
                }
                case 2:
                    if (!sub_14078c720()->vf53()) {
                        m_flags08 |= 2;
                        m_state0c = 3;
                    }
                    break;
                case 3: {
                    ResultNetworkResponse resp;
                    if (sub_14078c720()->vf54(&resp)) {
                        m_flags08 |= 4;
                        m_state0c = 0;
                        if (resp.m_val00 != 0 && resp.m_val04 > 0) {
                            sub_14083ab40();
                            sub_14083a910();
                        }
                    }
                    break;
                }
                default:
                    break;
                }
            }
        } else {
            m_state0c = 0;
        }
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
