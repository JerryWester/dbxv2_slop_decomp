#include "Game/Corn/Match/CSearcher.h"
#include <cstring>

namespace XG { namespace Game { namespace Corn { namespace Match {

// Existing manager provider; its body and opaque caller class stay unchanged.
void sub_140758310(CManager* owner, CSearcher* searcher);

// Opaque provider argument records. Sizes and fields below describe the
// buffers passed by this caller, rather than a recovered service API.
struct SearchFields84 { unsigned char data[0x84]; };
struct SearchWords20 { unsigned __int64 words[4]; };
struct SearchWords18 { unsigned __int64 words[3]; };
struct SearchRequest48 {
    unsigned int zero00;
    unsigned int manager04;
    unsigned int kind08;
    unsigned int count0c;
    unsigned __int64 flags10;
    SearchFields84* fields18;
    unsigned __int64 count20;
    SearchWords20* words28;
    unsigned __int64 count30;
    SearchWords18* words38;
    unsigned __int64 count40;
};
static_assert(sizeof(SearchRequest48) == 0x48, "caller request extent");

unsigned int sub_140755d20(SearchFields84* fields, const SessionSearchInfo* info);
unsigned int sub_140755cb0(void* savedWords, SearchWords20* words,
                         const SessionSearchInfo* info);
unsigned int sub_140756540(SearchWords18* words, const SessionSearchInfo* info);
const unsigned int* sub_1407580e0(CManager* manager);
const unsigned short* sub_1402c7ce0(CManager* manager);
void sub_14075b180();  // opaque callback address only; signature/body unrecovered
void sub_140764ff0(CSessionSub70* request, void (*callback)(), CSearcher* context);
void sub_140765410(CSessionSub70* request, unsigned short managerValue,
                   const SearchRequest48* parameters);
int sub_140043140(const void* object);  // existing folded word08 accessor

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

void CSearcher::StateSearch(int arg) {
    if (GetCount() != 0) {
        return;
    }

    SearchFields84 fields;
    std::memset(&fields, 0, sizeof fields);
    unsigned int fieldsCount = sub_140755d20(&fields, &m_info68);
    std::memset(m_unknownF8, 0, sizeof m_unknownF8);
    SearchWords20 words{};
    unsigned int wordsCount = sub_140755cb0(m_unknownF8, &words, &m_info68);
    SearchWords18 extra{};
    unsigned int extraCount = sub_140756540(&extra, &m_info68);

    unsigned int count = 20;
    if (m_valueA0 - 1 <= 18) {
        count = m_valueA0;
    }
    SearchRequest48 request{};
    request.manager04 = *sub_1407580e0(m_owner140);
    request.kind08 = 1;
    request.count0c = count;
    request.flags10 = 0x60000000;
    request.fields18 = &fields;
    request.count20 = fieldsCount;
    request.words28 = &words;
    request.count30 = wordsCount;
    request.words38 = &extra;
    request.count40 = extraCount;
    sub_140764ff0(&m_subB8, &sub_14075b180, this);
    sub_140765410(&m_subB8, *sub_1402c7ce0(m_owner140), &request);
    if (sub_140043140(&m_subB8) != 0) {
        ClearResults();
        if (m_phase138 >= 3) {
            SetResult(2, 0);
        }
        SetState(0);
        SetProc(&CSearcher::StateInit);
    }
}

// Opaque result-message view. Only the fields read by this callback are
// modeled; original nominal types and full node extent remain unrecovered.
struct SearchResponseNode {
    SearchResponseNode* next00;
    unsigned short value08;
    unsigned short value0a;
    unsigned char unknown0c[4];
    unsigned char data10[16];
    const unsigned char* data20;
    unsigned __int64 value28;
    unsigned int value30;
    unsigned char unknown34[0x14];
    unsigned __int64 value48;
    unsigned int value50;
};
struct SearchResponse {
    unsigned __int64 unknown00;
    unsigned int count08;
    unsigned int unknown0c;
    SearchResponseNode* head10;
};

void sub_14075b310(void* source, const char* format, unsigned __int64* value);
void sub_140765680(SearcherArrayElement* request, unsigned short managerValue,
                   unsigned __int64 key, unsigned __int64 token);
int sub_140764fd0(const SearcherArrayElement* request);
unsigned int sub_140047790(const SearcherArrayElement* request);
void sub_1403bc4b0(CSearchedSession* session, unsigned int value);
void sub_1403f0370(CSessionSub70* request);
int sub_140757130(SessionCreateInfo* info, unsigned int searchValue,
                 unsigned int nodeValue08, unsigned int zero,
                 unsigned __int64 nodeValue28, unsigned int nodeValue30,
                 unsigned __int64 nodeValue48, unsigned int nodeValue50);

void CSearcher::StatePing(int arg) {
    if (GetCount() == 0) {
        XG_SAFE_DELETE_ARRAY(m_arrayF0);
        m_arrayF0 = XG_NEW SearcherArrayElement[m_countA4];
        for (unsigned int i = 0; i < m_countA4; ++i) {
            unsigned __int64 key;
            sub_14075b310(m_resultsA8[i].vf08(), "%llx", &key);
            unsigned __int64 token = *m_resultsA8[i].Func75A230();
            unsigned short managerValue = *sub_1402c7ce0(m_owner140);
            sub_140765680(&m_arrayF0[i], managerValue, key, token);
        }
    }
    for (unsigned int i = 0; i < m_countA4; ++i) {
        if (sub_140764fd0(&m_arrayF0[i])) {
            if (!m_cancelB0) {
                return;
            }
            break;
        }
    }
    for (unsigned int i = 0; i < m_countA4; ++i) {
        unsigned int value = 0;
        if (!sub_140764fd0(&m_arrayF0[i]) &&
            !sub_140043140(&m_arrayF0[i])) {
            unsigned int raw = sub_140047790(&m_arrayF0[i]);
            if (raw > 0 && raw < 1000) {
                value = 1;
            } else if (raw >= 1000) {
                value = raw / 1000;
            }
        }
        sub_1403bc4b0(&m_resultsA8[i], value);
    }
    XG_SAFE_DELETE_ARRAY(m_arrayF0);
    SetState(0);
    SetProc(&CSearcher::StateInit);
}

void CSearcher::OnSearchResult(unsigned int unused, const void* unknown,
                               unsigned short kind, int result,
                               const SearchResponse* response) {
    if (result < 0) {
        ClearResults();
        if (result == -7) {
            if (m_phase138 >= 3) {
                SetResult(4, 0);
            }
        } else if (m_phase138 >= 3) {
            SetResult(2, 0);
        }
        SetState(0);
        SetProc(&CSearcher::StateInit);
        return;
    }
    if (kind != 8) {
        return;
    }
    sub_1403f0370(&m_subB8);
    if (m_cancelB0 || GetState() != 1) {
        SetState(0);
        SetProc(&CSearcher::StateInit);
        return;
    }
    if (!response) {
        ClearResults();
        if (m_phase138 >= 3) {
            SetResult(2, 0);
        }
        SetState(0);
        SetProc(&CSearcher::StateInit);
        return;
    }
    if (!response->count08) {
        SetProc(&CSearcher::StatePing);
        return;
    }
    m_countA4 = response->count08;
    m_resultsA8 = XG_NEW CSearchedSession[m_countA4];
    SearchResponseNode* node = response->head10;
    if (!node) {
        if (m_phase138 >= 3) {
            SetResult(2, 0);
        }
        ClearResults();
        return;
    }
    unsigned int count = 0;
    for (; count < m_countA4; ) {
        SessionCreateInfo info;
        unsigned int nodeValue08 = node->value08;
        unsigned int searchValue = sub_140043140(&m_info68);
        if (!sub_140757130(&info, searchValue, nodeValue08, 0,
                           node->value28, node->value30,
                           node->value48, node->value50)) {
            if (m_phase138 >= 3) {
                SetResult(2, 0);
            }
            ClearResults();
            break;
        }
        CSearchedSession* session = &m_resultsA8[count];
        session->Func75A280(node->data20 + 0x11);
        session->Func75A270(node->value08);
        session->Func75A260(node->value0a);
        session->Func75A330(node->data10);
        session->SetInfo(info);
        session->Func75A2B0(node->data20);
        ++count;
        node = node->next00;
    }
    m_countA4 = count;
    if (node) {
        if (m_phase138 >= 3) {
            SetResult(2, 0);
        }
        SetState(0);
        SetProc(&CSearcher::StateInit);
        ClearResults();
    } else {
        SetProc(&CSearcher::StatePing);
    }
}

}}}}
