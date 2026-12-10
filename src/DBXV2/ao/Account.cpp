#include "ao/Account.h"
#include "Drv/Drv.h"
#include "XG/Heap.h"

namespace XG {
namespace ao {

int GetDefaultUserId_14096aed0(int* out_id);
int CheckUserSignedIn_14001f590(int user_id, bool* out_signed_in);

Account* Account::s_instance = nullptr;

inline CAccount::CAccount() : m_user_id(-1), m_pad_index(-1), m_active_pad(-1), m_flag14(0) {
    GetDefaultUserId_14096aed0(&m_user_id);
}

void Account::Create() {
    s_instance = XG_NEW CAccount();
}

void Account::Destroy() {
    if (s_instance) {
        delete s_instance;
        s_instance = nullptr;
    }
}

Account* Account::GetInstance() {
    return s_instance;
}

int Account::IsValid() {
    return s_instance != nullptr;
}

int Account::IsOnline() const {
    return vf10();
}

void CAccount::ClearUser() {
    m_user_id = -1;
    m_pad_index = -1;
    m_flag14 = 0;
}

void CAccount::ClearPad() {
    m_pad_index = -1;
}

int CAccount::GetUserId() const {
    return m_user_id;
}

int CAccount::GetActivePadIndex() const {
    if (m_pad_index != -1 && Drv::Pad::GetStatus(static_cast<unsigned int>(m_active_pad)) != 2) {
        return m_active_pad;
    }
    return -1;
}

int CAccount::GetPadIndex() const {
    return m_pad_index;
}

void CAccount::Initialize() {
    GetDefaultUserId_14096aed0(&m_user_id);
    m_pad_index = -1;
    m_flag14 = 0;
}

int CAccount::IsFlag14() const {
    return m_flag14;
}

int CAccount::IsSignedIn() const {
    bool signed_in = false;
    if (CheckUserSignedIn_14001f590(m_user_id, &signed_in) == 0 && signed_in) {
        return 1;
    }
    return 0;
}

void CAccount::ResetPad() {
    m_pad_index = -1;
    m_flag14 = 1;
}

void CAccount::SetUserId(int id) {
    m_user_id = id;
    m_pad_index = -1;
    m_flag14 = 0;
}

void CAccount::SetPadIndex(int idx) {
    m_pad_index = idx;
    m_active_pad = idx;
}

}  // namespace ao
}  // namespace XG
