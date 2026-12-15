#include "Game/Corn/Match/CSearcher.h"

namespace XG { namespace Game { namespace Corn { namespace Match {

// Existing manager provider; its body and opaque caller class stay unchanged.
void sub_140758310(CManager* owner, CSearcher* searcher);

inline Searcher::~Searcher() {}

CSearcher::CSearcher(CManager* owner) {
    m_owner140 = owner;
    m_valueA0 = 0;
    m_countA4 = 0;
    m_resultsA8 = nullptr;
    m_arrayF0 = nullptr;
    SetResult(5, 0);
    SetState(0);
    SetProc(&CSearcher::StateInit);
}

inline CSearcher::~CSearcher() {
    XG_SAFE_DELETE_ARRAY(m_resultsA8);
    XG_SAFE_DELETE_ARRAY(m_arrayF0);
    sub_140758310(m_owner140, this);
}

void CSearcher::ClearResults() {
    m_countA4 = 0;
    XG_SAFE_DELETE_ARRAY(m_resultsA8);
    XG_SAFE_DELETE_ARRAY(m_arrayF0);
}

int CSearcher::IsBelowPhase3() {
    return GetPhase() < 3;
}

unsigned int CSearcher::GetPhase() const {
    return m_phase138;
}

void CSearcher::Finish() {
    if (m_phase138 >= 3) {
        SetResult(5, 0);
    }
}

CSearchedSession* CSearcher::GetResult(unsigned int index) {
    return &m_resultsA8[index];
}

void CSearcher::Start(const SessionSearchInfo& info, unsigned int value) {
    if (!IsIdle()) {
        if (m_phase138 >= 3) {
            SetResult(0, 0);
        }
        return;
    }
    ClearResults();
    m_info68 = info;
    m_valueA0 = value;
    m_cancelB0 = 0;
    SetState(1);
    SetProc(&CSearcher::StateSearch);
}

void CSearcher::Cancel() {
    if (!IsIdle()) {
        m_cancelB0 = 1;
    }
}

}}}}
