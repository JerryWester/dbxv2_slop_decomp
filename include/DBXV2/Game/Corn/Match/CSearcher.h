#pragma once
#include "Game/Corn/Match/CSession.h"
#include "Game/Corn/Match/CSearchedSession.h"
#include "Game/Corn/Match/SessionSearchInfo.h"

namespace XG { namespace Game { namespace Corn { namespace Match {

class CManager;

class Searcher {
public:
    virtual ~Searcher();
    virtual void Release() = 0;
    virtual int IsBelowPhase3() = 0;
    virtual unsigned int GetPhase() const = 0;
    virtual void Finish() = 0;
    virtual void Start(const SessionSearchInfo& info, unsigned int value) = 0;
    virtual void Cancel() = 0;
    virtual int IsIdle() = 0;
    virtual void vf08() = 0;
    virtual CSearchedSession* GetResult(unsigned int index) = 0;
    virtual void ClearResults() = 0;
};

// Virtual-deletion prefix only: the second array's element identity, full
// virtual interface and stride remain unknown. Never instantiated or indexed.
class SearcherArrayElement {
public:
    virtual ~SearcherArrayElement();
};

class CSearcher : public Searcher, public ao::CProc<CSearcher> {
public:
    CSearcher(CManager* owner);
    ~CSearcher() override;
    void Release() override;                // external shared slot 0x140326100
    int IsBelowPhase3() override;
    unsigned int GetPhase() const override;
    void Finish() override;
    void Start(const SessionSearchInfo& info, unsigned int value) override;
    void Cancel() override;
    int IsIdle() override;                  // external shared slot 0x140753a40
    void vf08() override;                   // external shared slot 0x1402d9c20
    CSearchedSession* GetResult(unsigned int index) override;
    void ClearResults() override;

private:
    void StateInit(int arg);                // external shared no-op 0x14001f580
    void StateSearch(int arg);              // external 0x14075ab60; body unreviewed
    void SetResult(unsigned int phase, unsigned int error) {
        m_phase138 = phase;
        m_error13c = error;
    }

    SessionSearchInfo m_info68;
    unsigned int m_valueA0;
    unsigned int m_countA4;
    CSearchedSession* m_resultsA8;
    int m_cancelB0;
    unsigned char m_unknownB4[4];
    CSessionSub70 m_subB8;
    SearcherArrayElement* m_arrayF0;
    unsigned char m_unknownF8[0x40];
    unsigned int m_phase138;
    unsigned int m_error13c;
    CManager* m_owner140;
};

static_assert(sizeof(CSearcher) == 0x148, "native constructor/caller extent");

}}}}
