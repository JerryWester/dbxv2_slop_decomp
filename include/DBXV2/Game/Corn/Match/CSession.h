#pragma once
#include "ao/CProcBase.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Corn {
namespace Match {

class Session {
public:
    virtual ~Session() {}
};

struct CSessionSub70 {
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

class CSessionSub280 {
public:
    virtual ~CSessionSub280() {}
    unsigned char m_pad08[0x50];
};

struct CSessionSub668 {
    ~CSessionSub668();  // sub_140766410 (0x60B)
    unsigned char m_data[0x60];
};

struct CSessionSub448 {
    ~CSessionSub448();  // sub_140764850 (0x40B)
    unsigned char m_data[0x40];
};

class CVoiceChat {
public:
    virtual ~CVoiceChat() { Finalize(); }
    void Finalize();  // sub_14075d760

    unsigned char m_pad08[0x60];   // +0x08..+0x67 (+0x2e0..+0x33f)
    CSessionSub668 m_sub68;        // +0x68..+0xc7 (+0x340..+0x39f)
    CSessionSub668 m_subc8;        // +0xc8..+0x127 (+0x3a0..+0x3ff)
    unsigned char m_pad128[0x48];  // +0x128..+0x16f (+0x400..+0x447)
    CSessionSub448 m_sub170;       // +0x170..+0x1af (+0x448..+0x487)
};

struct CSessionSub488 {
    ~CSessionSub488();  // sub_140764170 (0x38B)
    unsigned char m_data[0x38];
};

struct CSessionSub4C0 {
    ~CSessionSub4C0();  // sub_140751320 (0x48B)
    unsigned char m_data[0x48];
};

struct CSessionSub570 {
    ~CSessionSub570();  // sub_14075b3b0 (0xf8B)
    unsigned char m_data[0xf8];
};

class CSessionSub738 {
public:
    virtual ~CSessionSub738() { m_unk10 = 4; }
    unsigned __int64 m_unk08;  // +0x08 (+0x740)
    unsigned __int64 m_unk10;  // +0x10 (+0x748)
};

class CSession : public Session, public ao::CProc<CSession> {
public:
    virtual ~CSession();

    unsigned char m_pad68[0x08];   // +0x68..+0x6f
    CSessionSub70 m_sub70;         // +0x70..+0xa7
    CSessionSub70 m_suba8;         // +0xa8..+0xdf
    CSessionSub70 m_sube0;         // +0xe0..+0x117
    CSessionSub70 m_sub118;        // +0x118..+0x14f
    CSessionSub70 m_sub150;        // +0x150..+0x187
    CSessionSub70 m_sub188;        // +0x188..+0x1bf
    CSessionSub70 m_sub1c0;        // +0x1c0..+0x1f7
    unsigned char m_pad1f8[0x38];  // +0x1f8..+0x22f
    CSessionList230 m_list230;     // +0x230..+0x23f
    CSessionSub240 m_sub240;       // +0x240..+0x24f
    CSessionList250 m_list250;     // +0x250..+0x25f
    unsigned char m_pad260[0x08];  // +0x260..+0x267
    CSessionSub268 m_sub268;       // +0x268..+0x27f
    CSessionSub280 m_sub280;       // +0x280..+0x2d7
    CVoiceChat m_voice_chat;       // +0x2d8..+0x487
    CSessionSub488 m_sub488;       // +0x488..+0x4bf
    CSessionSub4C0 m_sub4c0;       // +0x4c0..+0x507
    unsigned char m_pad508[0x20];  // +0x508..+0x527
    CSessionSub4C0 m_sub528;       // +0x528..+0x56f
    CSessionSub570 m_sub570;       // +0x570..+0x667
    CSessionSub668 m_sub668;       // +0x668..+0x6c7
    CSessionSub668 m_sub6c8;       // +0x6c8..+0x727
    void* m_manager728;            // +0x728
    unsigned __int64 m_unk730;     // +0x730
    CSessionSub738 m_sub738;       // +0x738..+0x74f
};

}  // namespace Match
}  // namespace Corn
}  // namespace Game
}  // namespace XG
