#pragma once
#include "ao/CProcBase.h"
#include "XG/Heap.h"

// GUESS: voice-chat device query (game code outside the Corn classes).
int sub_1409760d0(unsigned int handle, int unused, unsigned char* out, int count);

namespace XG {
namespace Game {
namespace Corn {

// GUESS: network singleton (getter 0x1407537b0); slots 28/29 read and write the
// session address.
struct SessionAddress;
class CInternet {
public:
    static CInternet* GetInstance();
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06(); virtual void vf07();
    virtual void vf08(); virtual void vf09(); virtual void vf10(); virtual void vf11();
    virtual void vf12(); virtual void vf13(); virtual void vf14(); virtual void vf15();
    virtual void vf16(); virtual void vf17(); virtual void vf18(); virtual void vf19();
    virtual void vf20(); virtual void vf21(); virtual void vf22(); virtual void vf23();
    virtual void vf24(); virtual void vf25(); virtual void vf26(); virtual void vf27();
    virtual const SessionAddress* GetSessionAddress();          // [28] +0xe0
    virtual void SetSessionAddress(const SessionAddress* addr);  // [29] +0xe8
};

// 0x2d-byte address block copied byte-exact (16+16+8+4+1) into CSession+0x750.
struct SessionAddress {
    unsigned char m_data[0x2d];
};

// Transfer buffer embedded at CSession+0x340/+0x3a0/+0x668/+0x6c8 (0x60 bytes).
class CTransBuffer {
public:
    ~CTransBuffer();  // sub_140766410
    void Initialize(unsigned int size, unsigned int count, unsigned int members);  // sub_140766630
    int Send(unsigned int member, const void* data, unsigned int size, int reliable);  // sub_1407667f0
    int Receive(unsigned int member, unsigned int size);  // sub_1407665c0
    int GetSize(unsigned int member);                     // sub_1407665e0
    int Peek(unsigned int member, unsigned int size);     // sub_140766610
    unsigned char m_data[0x60];
};

namespace Match {

class CSessionSub4C0;
class SessionJoinSource;
class CMemberInfo;

// Session's native 47-slot prefix. Signatures use the existing derived ABI
// views; original nominal types/names are still partial. Optional defaults
// stay external shared-stub declarations, including uncertain return semantics.
class Session {
public:
    virtual ~Session() {}
    virtual void vf01() = 0;
    virtual int IsActive() = 0;
    virtual unsigned int GetPhase() const = 0;
    virtual void Abort() = 0;
    virtual void Create(const CSessionSub4C0* info) = 0;
    virtual void Join(const SessionJoinSource* source) = 0;
    virtual int IsConnecting() = 0;
    virtual int IsConnected() = 0;
    virtual void Leave() = 0;
    virtual int IsLeaving() = 0;
    virtual int IsIdle() = 0;
    virtual int AreMembersReady() = 0;
    virtual void vf13() = 0;
    virtual unsigned int GetMemberCapacity() const = 0;
    virtual unsigned int GetMemberCount() const = 0;
    virtual int GetHostIndex() const = 0;
    virtual int GetLocalIndex() const = 0;
    virtual CMemberInfo* GetMember(unsigned int index) = 0;
    virtual CSessionSub4C0* GetInfo() = 0;
    virtual void vf20();  // existing shared default; declaration only
    virtual void vf21(float);  // existing shared default; declaration only
    virtual void vf22(float);  // existing shared default; declaration only
    virtual void vf23(float);  // existing shared default; declaration only
    virtual int IsVoiceChatActive() const;  // existing shared default; declaration only
    virtual int IsVoiceChatClosed() const;  // existing shared default; declaration only
    virtual int SetVoiceChatMute(int mute);  // existing shared default; declaration only
    virtual int IsVoiceChatTalking();  // existing shared default; declaration only
    virtual int SetMemberValue(unsigned int index, int value);  // existing shared default; declaration only
    virtual int MemberFn9910(unsigned int index);  // existing shared default; declaration only
    virtual void AddRecentMember(unsigned int index, int flag) = 0;
    virtual void vf31(float);  // existing shared default; declaration only
    virtual void RequestKick() = 0;
    virtual int GetKickResult() const = 0;
    virtual void SetInfo(const CSessionSub4C0* info) = 0;
    virtual int IsInfoUpdated() const = 0;
    virtual int GetInfoResult() const = 0;
    virtual void ClearInfoResult() = 0;
    virtual void RequestLock() = 0;
    virtual int GetLockResult() const = 0;
    virtual void RequestClose() = 0;
    virtual int GetCloseResult() const = 0;
    virtual void RequestOpen(int value) = 0;
    virtual void SendReliable(unsigned int member, const void* data, unsigned int size, int reliable) = 0;
    virtual int GetReceivedSize(unsigned int member) = 0;
    virtual int PeekReceived(unsigned int member, unsigned int size) = 0;
    virtual int ReadReceived(unsigned int member, unsigned int size) = 0;
};

struct CSessionSub70 {
    CSessionSub70();   // external sub_140764e30; also embedded in CSearcher
    ~CSessionSub70();  // sub_140764f70 (0x38B)
    unsigned char m_data[0x38];
};

struct CSessionList230 {
    ~CSessionList230() {
        Clear();
        XG::HeapFree(m_head);
    }
    void Clear();  // sub_140763fa0
    void* m_head;
    unsigned __int64 m_size;
};

struct CSessionSub240 {
    ~CSessionSub240();  // sub_140046b10 (0x10B)
    unsigned char m_data[0x10];
};

struct CSessionList250 {
    ~CSessionList250() {
        Clear();
        XG::HeapFree(m_head);
    }
    void Clear();  // sub_140764020
    void* m_head;
    unsigned __int64 m_size;
};

struct CSessionSub268 {
    ~CSessionSub268();  // sub_14003e8b0 (0x18B)
    unsigned char m_data[0x18];
};

// Recent-member ring at CSession+0x280: up to six member keys with a flag each.
class CSessionSub280 {
public:
    virtual ~CSessionSub280() {}
    unsigned int m_count;     // +0x08 (+0x288)
    unsigned int m_pad0c;     // +0x0c
    void* m_keys[6];          // +0x10 (+0x290)
    int m_flags[6];           // +0x40 (+0x2c0)
};

struct CSessionSub448 {
    ~CSessionSub448();  // sub_140764850 (0x40B)
    unsigned char m_data[0x40];
};

class CVoiceChat {
public:
    virtual ~CVoiceChat() { Finalize(); }
    void Finalize();          // sub_14075d760
    int SetMute(int mute);    // sub_140763090
    int IsTalking() const {
        if (!m_active) {
            return 0;
        }
        unsigned char talking = 0;
        if (sub_1409760d0(m_pad08, 0, &talking, 1)) {
            return 0;
        }
        return talking != 1;
    }

    unsigned int m_pad08;          // +0x08 (+0x2e0)
    unsigned char m_pad0c[0x44];   // +0x0c..+0x4f
    int m_active;                  // +0x50 (+0x328)
    int m_unk54;                   // +0x54
    int m_state;                   // +0x58 (+0x330)
    unsigned char m_pad5c[0x0c];   // +0x5c..+0x67
    CTransBuffer m_sub68;          // +0x68..+0xc7 (+0x340..+0x39f)
    CTransBuffer m_subc8;          // +0xc8..+0x127 (+0x3a0..+0x3ff)
    unsigned char m_pad128[0x48];  // +0x128..+0x16f (+0x400..+0x447)
    CSessionSub448 m_sub170;       // +0x170..+0x1af (+0x448..+0x487)
};

struct CSocketUDPP2P {
    ~CSocketUDPP2P();  // sub_140764170
    unsigned char m_data[0x10];
};

// GUESS: session parameters (vtable 0x1410fd1e0), embedded at +0x4c0 and +0x528.
class CSessionSub4C0 {
public:
    ~CSessionSub4C0();                           // sub_140751320
    void Assign(const CSessionSub4C0* other);    // sub_140751340
    int GetMaxMembers() const;                   // sub_140751790
    int GetType() const;                         // ICF 0x140043140 (+0x08)
    unsigned char m_data[0x48];
};

struct CSessionSub570 {
    ~CSessionSub570();                // sub_14075b3b0 (0xf8B)
    void Assign(const void* source);  // sub_14075b3c0
    unsigned char m_data[0xf8];
};

// Source passed to CSession slot 6; GetFlag20 is the ICF accessor 0x1402a6bb0.
class SessionJoinSource {
public:
    int GetFlag20() const;
};

// Member slot (0x198 bytes, polymorphic) in CSession::m_members.
class CMemberInfo {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06(); virtual int vf07();
    void* GetKey() const;           // ICF 0x1402510f0 (+0x10)
    int GetTransIndex();            // sub_1407598c0
    int Fn9900();                   // 0x140759900
    int Fn9910();                   // 0x140759910
    int Fn9b70(int value);          // sub_140759b70
    int Fn9b90(int value);          // sub_140759b90
    unsigned char m_data[0x190];
};

// Per-member transfer state (0x40 bytes) in CSession::m_trans.
class CMemberTrans {
public:
    int IsReady();  // sub_140759f90
    unsigned char m_data[0x40];
};

class CSessionSub738 {
public:
    virtual ~CSessionSub738() {
        m_unk10 = 4;
        m_unk14 = 0;
    }
    void Request(const SessionAddress* addr, int kind, void* arg);  // sub_140762240
    int m_unk08;   // +0x08 (+0x740)
    int m_unk0c;   // +0x0c (+0x744)
    int m_unk10;   // +0x10 (+0x748)
    int m_unk14;   // +0x14 (+0x74c)
};

class CSession : public Session, public ao::CProc<CSession> {
public:
    virtual ~CSession();
    virtual void vf01();                                     // [1] ICF 0x140326100
    virtual int IsActive();                                  // [2]
    virtual unsigned int GetPhase() const;                          // [3] ICF 0x14010f430
    virtual void Abort();                                    // [4]
    virtual void Create(const CSessionSub4C0* info);         // [5]
    virtual void Join(const SessionJoinSource* source);      // [6]
    virtual int IsConnecting();                              // [7]
    virtual int IsConnected();                               // [8]
    virtual void Leave();                                    // [9]
    virtual int IsLeaving();                                 // [10]
    virtual int IsIdle();                                    // [11] ICF 0x140753a40
    virtual int AreMembersReady();                           // [12]
    virtual void vf13();                                     // [13] ICF 0x14057b650
    virtual unsigned int GetMemberCapacity() const;          // [14]
    virtual unsigned int GetMemberCount() const;             // [15] ICF 0x14029ae80
    virtual int GetHostIndex() const;                        // [16] ICF 0x14075d8c0
    virtual int GetLocalIndex() const;                       // [17] ICF 0x1405ade60
    virtual CMemberInfo* GetMember(unsigned int index);      // [18]
    virtual CSessionSub4C0* GetInfo();                       // [19]
    virtual void vf20();                                     // [20]
    virtual void vf21(float); virtual void vf22(float); virtual void vf23(float);  // ICF stubs
    virtual int IsVoiceChatActive() const;                   // [24]
    virtual int IsVoiceChatClosed() const;                   // [25]
    virtual int SetVoiceChatMute(int mute);                  // [26]
    virtual int IsVoiceChatTalking();                        // [27]
    virtual int SetMemberValue(unsigned int index, int value);  // [28]
    virtual int MemberFn9910(unsigned int index);            // [29]
    virtual void AddRecentMember(unsigned int index, int flag);  // [30]
    virtual void vf31(float);                                // [31] ICF stub
    virtual void RequestKick();                              // [32]
    virtual int GetKickResult() const;                       // [33]
    virtual void SetInfo(const CSessionSub4C0* info);        // [34]
    virtual int IsInfoUpdated() const;                       // [35]
    virtual int GetInfoResult() const;                       // [36]
    virtual void ClearInfoResult();                          // [37]
    virtual void RequestLock();                              // [38]
    virtual int GetLockResult() const;                       // [39]
    virtual void RequestClose();                             // [40]
    virtual int GetCloseResult() const;                      // [41]
    virtual void RequestOpen(int value);                     // [42]
    virtual void SendReliable(unsigned int member, const void* data, unsigned int size, int reliable);  // [43]
    virtual int GetReceivedSize(unsigned int member);        // [44]
    virtual int PeekReceived(unsigned int member, unsigned int size);     // [45]
    virtual int ReadReceived(unsigned int member, unsigned int size);     // [46]
    virtual SessionAddress* GetAddress();                    // [47]
    virtual void SetAddress(const SessionAddress* addr);     // [48]
    virtual void RefreshAddress();                           // [49]
    virtual int NotifyLocalMember();                         // [50]
    virtual void RequestAddress(void* arg);                   // [51]
    virtual int SetMemberValue2(unsigned int index, int value);  // [52]
    virtual int MemberFn9900(unsigned int index);            // [53]
    virtual void Send(unsigned int member, const void* data, unsigned int size, int reliable,
                      int type);                             // [54]
    virtual int OnReceive(unsigned int member, const unsigned char* data, unsigned int size,
                          int reliable);                     // [55]

private:
    void ResetPhase(int phase) {
        if (m_phase >= 8) {
            m_phase = phase;
            m_unk6c = 0;
        }
    }
    int GetKind() {
        if (m_info528.GetType() == 6 || m_info528.GetType() == 7 || m_info528.GetType() == 8 ||
            m_info528.GetType() == 20 || m_info528.GetType() == 21 || m_info528.GetType() == 18 ||
            m_info528.GetType() == 19) {
            return 1;
        }
        if (m_info528.GetType() == 13 || m_info528.GetType() == 14) {
            return 2;
        }
        return 0;
    }
    void InitMembers(unsigned int count);  // sub_14075cfa0
    void InitTrans(unsigned int count);    // sub_14075d0e0

public:
    unsigned int m_phase;          // +0x68
    int m_unk6c;                   // +0x6c
    CSessionSub70 m_sub70;         // +0x70..+0xa7
    CSessionSub70 m_suba8;         // +0xa8..+0xdf
    CSessionSub70 m_sube0;         // +0xe0..+0x117
    CSessionSub70 m_sub118;        // +0x118..+0x14f
    CSessionSub70 m_sub150;        // +0x150..+0x187
    CSessionSub70 m_sub188;        // +0x188..+0x1bf
    CSessionSub70 m_sub1c0;        // +0x1c0..+0x1f7
    unsigned char m_pad1f8[0x20];  // +0x1f8..+0x217
    unsigned int m_member_capacity;  // +0x218
    unsigned int m_member_count;     // +0x21c
    int m_host_index;                // +0x220
    int m_local_index;               // +0x224
    CMemberInfo* m_members;          // +0x228
    CSessionList230 m_list230;     // +0x230..+0x23f
    CSessionSub240 m_sub240;       // +0x240..+0x24f
    CSessionList250 m_list250;     // +0x250..+0x25f
    unsigned char m_pad260[0x08];  // +0x260..+0x267
    CSessionSub268 m_sub268;       // +0x268..+0x27f
    CSessionSub280 m_recent;       // +0x280..+0x2d7
    CVoiceChat m_voice_chat;       // +0x2d8..+0x487
    CSocketUDPP2P m_socket;        // +0x488..+0x497
    CMemberTrans* m_trans;         // +0x498
    unsigned int m_trans_count;    // +0x4a0
    unsigned int m_unk4a4;         // +0x4a4
    unsigned int m_unk4a8;         // +0x4a8
    int m_unk4ac;                  // +0x4ac
    int m_kick_result;             // +0x4b0
    int m_unk4b4;                  // +0x4b4
    int m_lock_result;             // +0x4b8
    unsigned int m_pad4bc;         // +0x4bc
    CSessionSub4C0 m_info4c0;      // +0x4c0..+0x507
    int m_unk508;                  // +0x508
    int m_info_updated;            // +0x50c
    int m_info_result;             // +0x510
    int m_unk514;                  // +0x514
    int m_close_result;            // +0x518
    int m_unk51c;                  // +0x51c
    int m_unk520;                  // +0x520
    int m_unk524;                  // +0x524
    CSessionSub4C0 m_info528;      // +0x528..+0x56f
    CSessionSub570 m_sub570;       // +0x570..+0x667
    CTransBuffer m_trans668;       // +0x668..+0x6c7
    CTransBuffer m_trans6c8;       // +0x6c8..+0x727
    void* m_manager728;            // +0x728
    unsigned __int64 m_unk730;     // +0x730
    CSessionSub738 m_sub738;       // +0x738..+0x74f
    SessionAddress m_address;      // +0x750..+0x77c
};

}  // namespace Match
}  // namespace Corn
}  // namespace Game
}  // namespace XG
