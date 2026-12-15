#pragma once
#include "ao/CProcBase.h"
#include "ao/CThreadBase.h"

namespace XG { namespace Game { namespace Network {

// Uncalled declaration-only placeholders preserve observed slot order.
// Their signatures/names are not a recovered score/rank API.
class Leaderboard {
public:
    virtual void UncalledPrimary00() = 0;
    virtual void UncalledPrimary01() = 0;
    virtual void UncalledPrimary02() = 0;
    virtual void UncalledPrimary03() = 0;
    virtual void UncalledPrimary04() = 0;
    virtual void Cleanup() = 0;
    virtual void UncalledPrimary06() = 0;
    virtual void UncalledPrimary07() = 0;
    virtual void UncalledPrimary08() = 0;
    virtual void UncalledPrimary09() = 0;
    virtual void UncalledPrimary10() = 0;
    virtual void UncalledPrimary11() = 0;
    virtual void UncalledPrimary12() = 0;
    virtual void UncalledPrimary13() = 0;
    virtual ~Leaderboard() {}
};

class CLeaderboard : public Leaderboard,
                     public ao::CProc<CLeaderboard>,
                     public ao::CThreadBase {
public:
    CLeaderboard();
    ~CLeaderboard() override;
    static void Create();  // guessed name: singleton replacement/allocation
    void UncalledPrimary00() override;
    void UncalledPrimary01() override;
    void UncalledPrimary02() override;
    void UncalledPrimary03() override;
    void UncalledPrimary04() override;
    void Cleanup() override;
    void UncalledPrimary06() override;
    void UncalledPrimary07() override;
    void UncalledPrimary08() override;
    void UncalledPrimary09() override;
    void UncalledPrimary10() override;
    void UncalledPrimary11() override;
    void UncalledPrimary12() override;
    void UncalledPrimary13() override;
    void Run(void* arg) override;  // external; no thread/score body recovered

private:
    // Stored CProc callback ABI follows the existing template contract.
    // Native target1f580; original nominal name remains unknown, body unread.
    void StoredProc1F580(int arg);
    unsigned int m_opaqueB8;
    unsigned int m_paddingBC;
    unsigned __int64 m_opaqueC0;
    unsigned int m_opaqueC8;
    unsigned int m_paddingCC;
    unsigned __int64 m_opaqueD0;
    unsigned __int64 m_opaqueD8;
    unsigned __int64 m_opaqueE0;
    unsigned int m_opaqueE8;
    unsigned int m_paddingEC;
    unsigned __int64 m_opaqueF0;
    unsigned __int64 m_opaqueF8;
    unsigned __int64 m_opaque100;
    unsigned int m_opaque108;
    unsigned int m_opaque10C;
    ao::CMutex m_mutex110;  // owned member; CThreadBase+68 is a public base
    unsigned __int64 m_opaque140;
    unsigned __int64 m_opaque148;
    unsigned __int64 m_opaque150;
    unsigned int m_opaque158[10];
};
static_assert(sizeof(CLeaderboard) == 0x180, "observed allocation extent");

}}}
