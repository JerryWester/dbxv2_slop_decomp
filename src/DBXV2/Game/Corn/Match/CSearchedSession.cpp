#include "Game/Corn/Match/CSearchedSession.h"
#include <cstring>

namespace XG { namespace Game { namespace Corn { namespace Match {

inline SearchedSession::~SearchedSession() {}

CSearchedSession::CSearchedSession() {
    std::memset(m_data08, 0, sizeof m_data08);
    std::memset(m_words8c, 0, sizeof m_words8c);
    m_value98 = 0;
    std::memset(m_dataE8, 0, sizeof m_dataE8);
}

CSearchedSession::~CSearchedSession() {}

void CSearchedSession::SetInfo(const SessionCreateInfo& info) {
    m_infoA0 = info;
}

SessionCreateInfo* CSearchedSession::GetInfo() {
    return &m_infoA0;
}

CSessionJoinInfo* CSearchedSession::CreateJoinInfo() {
    CSessionJoinInfo* info = XG_NEW CSessionJoinInfo();
    info->Func75B640(&m_value98);
    info->SetKind(m_words8c[0]);
    return info;
}

}}}}
