#include "Game/Corn/Match/CSession.h"
#include <string.h>


namespace XG {
namespace Game {
namespace Corn {
namespace Match {

extern void sub_140761020(CSession* self);
extern void sub_140758390(void* manager, CSession* self);

// Wire header in front of every CSession packet.
struct PacketHeader {
    unsigned char m_type;
    unsigned char m_pad;
    unsigned short m_magic;  // 0x1015
};

CSession::~CSession() {
    sub_140761020(this);
    sub_140758390(m_manager728, this);
}

void CSession::RequestOpen(int value) {
    if (GetLocalIndex() == GetHostIndex()) {
        m_unk51c = 1;
        m_unk520 = value;
        return;
    }
    ResetPhase(0);
    Leave();
}

void CSession::Abort() {
    ResetPhase(9);
}

void CSession::ClearInfoResult() {
    m_info_result = 0;
}

void CSession::Create(const CSessionSub4C0* info) {
    if (!IsIdle()) {
        ResetPhase(0);
        Leave();
        return;
    }
    sub_140761020(this);
    InitMembers(info->GetMaxMembers());
    InitTrans(info->GetMaxMembers());
    m_trans668.Initialize(0x8000, 0x100, info->GetMaxMembers());
    m_trans6c8.Initialize(0x8000, 0x100, info->GetMaxMembers());
    m_unk524 = 1;
    m_info528.Assign(info);
    SetState(1);
}

void CSession::RequestClose() {
    if (GetLocalIndex() == GetHostIndex()) {
        m_unk514 = 1;
        return;
    }
    ResetPhase(0);
    Leave();
}

CSessionSub4C0* CSession::GetInfo() {
    return &m_info528;
}

unsigned int CSession::GetMemberCapacity() const {
    return m_member_capacity;
}

CMemberInfo* CSession::GetMember(unsigned int index) {
    return &m_members[index];
}

SessionAddress* CSession::GetAddress() {
    return &m_address;
}

int CSession::ReadReceived(unsigned int member, unsigned int size) {
    if (IsConnected()) {
        return m_trans6c8.Receive(member, size);
    }
    return 0;
}

int CSession::GetReceivedSize(unsigned int member) {
    if (IsConnected()) {
        return m_trans6c8.GetSize(member);
    }
    return 0;
}

int CSession::PeekReceived(unsigned int member, unsigned int size) {
    if (IsConnected()) {
        return m_trans6c8.Peek(member, size);
    }
    return 0;
}

void CSession::RequestAddress(void* arg) {
    int kind = GetKind();
    RefreshAddress();
    m_sub738.Request(GetAddress(), kind, arg);
}

int CSession::AreMembersReady() {
    for (unsigned int i = 0; i < GetMemberCount(); ++i) {
        CMemberInfo* member = GetMember(i);
        if (i != GetLocalIndex()) {
            int trans = member->GetTransIndex();
            if (trans < 0 || static_cast<unsigned int>(trans) >= m_trans_count || !m_trans[static_cast<unsigned int>(trans)].IsReady()) {
                return 0;
            }
        }
    }
    return 1;
}

int CSession::GetCloseResult() const {
    return m_close_result;
}

int CSession::IsActive() {
    return GetPhase() < 8;
}

int CSession::MemberFn9900(unsigned int index) {
    return m_members[index].Fn9900();
}

int CSession::IsConnected() {
    return GetState() == 4;
}

int CSession::IsConnecting() {
    if (GetState() == 1 || GetState() == 2 || GetState() == 3) {
        return 1;
    }
    return 0;
}

int CSession::IsLeaving() {
    return GetState() == 5;
}

int CSession::GetKickResult() const {
    return m_kick_result;
}

int CSession::IsVoiceChatTalking() {
    return m_voice_chat.IsTalking();
}

int CSession::IsVoiceChatClosed() const {
    return m_voice_chat.m_state == 5;
}

int CSession::IsVoiceChatActive() const {
    return m_voice_chat.m_active;
}

int CSession::MemberFn9910(unsigned int index) {
    return m_members[index].Fn9910();
}

int CSession::NotifyLocalMember() {
    if (!IsConnected()) {
        return 0;
    }
    return GetMember(GetLocalIndex())->vf07();
}

int CSession::GetLockResult() const {
    return m_lock_result;
}

int CSession::GetInfoResult() const {
    return m_info_result;
}

int CSession::IsInfoUpdated() const {
    return m_info_updated;
}

void CSession::Join(const SessionJoinSource* source) {
    if (!IsIdle()) {
        ResetPhase(0);
        Leave();
        return;
    }
    sub_140761020(this);
    int flag = source->GetFlag20();
    m_unk524 = 0;
    m_sub570.Assign(source);
    if (flag) {
        SetState(3);
    } else {
        SetState(2);
    }
}

void CSession::AddRecentMember(unsigned int index, int flag) {
    if (m_members == nullptr) {
        return;
    }
    int is_new = flag == 1;
    void* key = m_members[index].GetKey();
    unsigned int i;
    for (i = 0; i < m_recent.m_count; ++i) {
        if (m_recent.m_keys[i] == key) {
            return;
        }
    }
    if (m_recent.m_count >= 6) {
        for (i = 1; i < m_recent.m_count; ++i) {
            m_recent.m_keys[i - 1] = m_recent.m_keys[i];
        }
        --m_recent.m_count;
    }
    m_recent.m_keys[m_recent.m_count] = key;
    m_recent.m_flags[m_recent.m_count] = is_new;
    ++m_recent.m_count;
}

void CSession::Leave() {
    if (!IsLeaving() && !IsIdle()) {
        SetState(5);
    }
}

void CSession::RequestKick() {
    if (GetLocalIndex() == GetHostIndex() && GetState() == 4 && GetLockResult()) {
        m_unk4ac = 1;
        return;
    }
    ResetPhase(5);
    Leave();
}

void CSession::RefreshAddress() {
    m_address = *CInternet::GetInstance()->GetSessionAddress();
}

void CSession::Send(unsigned int member, const void* data, unsigned int size, int reliable, int type) {
    if (IsConnected()) {
        unsigned int total = size + 4;
        unsigned char* buffer = XG_NEW unsigned char[total];
        PacketHeader header;
        header.m_magic = 0x1015;
        header.m_type = static_cast<unsigned char>(type);
        header.m_pad = 0;
        *reinterpret_cast<PacketHeader*>(buffer) = header;
        memcpy(buffer + 4, data, size);
        if (!m_trans668.Send(member, buffer, total, reliable != 0) && reliable) {
            ResetPhase(5);
        }
        if (buffer) {
            delete[] buffer;
        }
    }
}

void CSession::SendReliable(unsigned int member, const void* data, unsigned int size, int reliable) {
    if (IsConnected()) {
        Send(member, data, size, reliable, 1);
    }
}

int CSession::SetMemberValue2(unsigned int index, int value) {
    return m_members[index].Fn9b70(value);
}

int CSession::SetVoiceChatMute(int mute) {
    return m_voice_chat.SetMute(mute);
}

int CSession::SetMemberValue(unsigned int index, int value) {
    return m_members[index].Fn9b90(value);
}

void CSession::SetAddress(const SessionAddress* addr) {
    m_address = *addr;
    CInternet::GetInstance()->SetSessionAddress(addr);
}

void CSession::RequestLock() {
    if (GetLocalIndex() == GetHostIndex() && GetState() == 4 && GetKickResult()) {
        m_unk4b4 = 1;
        return;
    }
    ResetPhase(5);
    Leave();
}

void CSession::SetInfo(const CSessionSub4C0* info) {
    m_info4c0.Assign(info);
    m_unk508 = 1;
    m_info_updated = 1;
    m_info_result = 0;
}

}  // namespace Match
}  // namespace Corn
}  // namespace Game
}  // namespace XG
