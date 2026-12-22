#pragma once
#include "XG/Heap.h"
#include "XG/Monitor.h"
#include "XG/RingQueue.h"
#include "Job/Helper.h"
#include "Game/MatchingLobby/CMap.h"
#include "Game/MatchingLobby/INetPacket.h"
#include "Game/MatchingLobby/MemberProfile.h"

namespace XG {
namespace Game {
namespace MatchingLobby {

class INetworkEvent;

// GUESS: name. The manager's table of member profiles; contents unknown.
struct MemberProfileTable {
    MemberProfileTable();   // sub_14046c880
    ~MemberProfileTable();  // sub_14046c9c0
    void Clear();            // ICF sub_14014fa70
    // GUESS: names. Store the blocks of the member with this key.
    void SetMember(unsigned __int64 unknown, unsigned __int64 key, int session);  // sub_14046c9f0
    void SetStatus(unsigned __int64 key, ProfileStatus status);                   // sub_14046dbf0
    void SetBlock5c(unsigned __int64 key, ProfileBlock5c block);                  // sub_14046db30
    void SetBlock14(unsigned __int64 key, ProfileBlock14 block);                  // sub_14046dcc0
    unsigned char m_data[0x228];
};

// RTTI: MatchingLobby::NetworkManager : Job::Helper, Lobby::CSingleton
// (vtable 0x14109ad68, instance dat_14158b2e0, 0x328 bytes). Holds the
// matching-lobby network events and runs one job per event.
class NetworkManager : public Job::Helper, public Lobby::CSingleton<NetworkManager> {
public:
    NetworkManager();            // 0x14046ae80
    virtual ~NetworkManager();   // only the deleting body 0x14046b0d0 exists

    static NetworkManager* GetInstance() {
        if (s_instance == nullptr) {
            s_instance = XG_NEW NetworkManager();
        }
        return s_instance;
    }

    // GUESS: every name below.
    void Finalize();                                        // 0x14046b200
    static int GetHostSession();                            // 0x14046b260
    int GetSessionValue(int session);                       // 0x14046b2a0
    static int IsConnected();                               // 0x14046b2e0
    INetworkEvent* AddEvent(INetworkEvent* event, int start);  // 0x14046b300
    void Send(INetPacket* packet, int flag, int target);    // 0x14046b3d0
    void Queue(INetPacket* packet, int flag, int target);   // 0x14046b3f0
    void Start(int value);                                  // 0x14046b4b0
    void UpdateSession();                                   // 0x14046b550

    static NetworkManager* s_instance;

private:
    Job::HandlePrefix* StartJob(unsigned int index);        // 0x14046b580

    // Not implemented here.
    void Func46BB10();
    void Func46C020(int flag, const void* data, int size, int target, int value);
    void Func46C1D0(INetPacket* packet, int flag, int session, int target);

public:
    Monitor m_monitor20;                        // +0x20
    int m_ownsNet48;                            // set when the constructor created CNetLite
    int m_active4c;                             // set by Start
    int m_session50;                            // own session slot
    int m_host54;                               // own slot is the host's, or offline
    int m_hostSession58;
    int m_value5c;                              // argument of Start, passed to INetworkEvent::vf10
    int m_unknown60;
    int m_unknown64;
    MemberProfileTable m_members68;             // +0x68
    RingQueue<INetworkEvent*> m_events290;      // +0x290
    RingQueue<Job::HandlePrefix*> m_jobs2d8;    // +0x2d8, one per event
    void* m_unknown320;                         // +0x320
};
static_assert(sizeof(NetworkManager) == 0x328, "observed allocation size");

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
