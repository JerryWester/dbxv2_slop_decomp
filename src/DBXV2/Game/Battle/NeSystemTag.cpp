#include "Game/Battle/NeSystemTag.h"
#include "Game/Common/FrameTiming.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Battle player (battle system +0x3a58 table; see Mob).
struct NeBattlePlayer {
    unsigned char m_unknown00[0x44];
    unsigned int m_index44;
};

// GUESS: names. State of the ultimate attacks; also handles the tag notices.
struct SystemUltController {
    int IsTagReady();                    // sub_1401744e0
    int Func1401745d0();                 // keeps the waiting notices
    void SetTagPlayers(int players);     // sub_1401740b0
    void StartTag(int players);          // sub_140174d50
};

// GUESS: names. Battle system (dat_1415681c0).
struct SystemUltBattleSystem {
    unsigned char m_unknown0000[0x4b40];
    SystemUltController m_ult4b40;  // +0x4b40
};
extern SystemUltBattleSystem* g_1415681c0;

NeSystemTag::Vote::Vote() {
}

NeSystemTag::NeSystemTag() {
    vf01();
}

int NeSystemTag::GetPacketType() {
    return 0x0c;
}

int NeSystemTag::vf07() {
    return 0x0b;
}

// The host announced a tag; it is handled on a later update.
int NeSystemTag::vf06(NetPacketBase* packet) {
    if (SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        const Notice* notice = static_cast<const Notice*>(packet->GetData());
        if (notice != nullptr) {
            m_notices108.Push(*notice);
            return 1;
        }
    }
    return 0;
}

// Host: notes an answer while a vote runs. As in retail, the answer only counts when
// its sequence is not newer than the stored one, the opposite of NeSystemUlt.
int NeSystemTag::vf05(NetPacketBase* packet) {
    const SystemReplyTagReqData* data = CPacketSystemReplyTagReq::GetBody(packet);
    const NetPacketHead* head = static_cast<const NetPacketHead*>(packet->m_data08);
    int session = head->m_session02;
    SystemReplyTagReqData& reply = m_vote48.m_replies00[0][session].m_request00;
    if (static_cast<unsigned int>(reply.m_head.m_sequence04) >= static_cast<unsigned int>(head->m_sequence04) &&
        m_vote48.m_activea8 != 0) {
        unsigned int bit = 1 << session;
        if (data->m_reply08 != 0) {
            m_vote48.m_agreedac |= bit;
        }
        m_vote48.m_answeredb4 |= bit;
        reply = *data;
        return 1;
    }
    return 0;
}

// Takes the player out of the vote and of the waiting notices.
void NeSystemTag::vf03(const NeBattlePlayer* player) {
    if (player == nullptr) {
        return;
    }
    unsigned int mask = ~(1 << player->m_index44);
    m_vote48.m_agreedac &= mask;
    m_vote48.m_playersb0 &= mask;
    m_vote48.m_answeredb4 &= mask;
    unsigned int bit = 1 << player->m_index44;
    for (unsigned int i = 0; i < m_notices108.GetCount(); ++i) {
        m_notices108.At(i).m_data00.m_players08 &= ~bit;
    }
}

void NeSystemTag::Begin(int player, unsigned int players) {
    if (g_14157f0b0->IsHost() && players != 0) {
        m_vote48.Reset(1);
        m_vote48.m_playersb0 = players;
        m_vote48.m_activea8 = 1;
    }
}

// Host: announces who agreed once everyone answered or ten seconds passed.
// Everyone: handles the next waiting notice.
void NeSystemTag::vf04(Job::HandlePrefix* job) {
    NeNetworkManager* network = g_14157f0b0;
    if (m_vote48.m_activea8 != 0) {
        m_vote48.m_timeb8 += Common::GetFrameDelta();
    }
    if (m_vote48.m_activea8 != 0 &&
        (m_vote48.m_playersb0 == m_vote48.m_answeredb4 || m_vote48.m_timeb8 > 10.0f)) {
        Vote& vote = m_vote48;
        SystemTagNtcData data;
        data.m_head.SetSession(network->GetLocalPlayer());
        data.m_head.m_sequence04 = NextSequence();
        data.m_players08 = vote.m_agreedac & vote.m_playersb0;
        CPacketSystemTagNtc packet(&data);
        network->Send(&packet, 4, 1);
        vote.Reset(1);
    }
    if (m_notices108.GetCount() > 0) {
        SystemUltController& controller = g_1415681c0->m_ult4b40;
        if (controller.IsTagReady()) {
            const SystemTagNtcData* notice = &m_notices108.Pop()->m_data00;
            controller.SetTagPlayers(notice->m_players08);
            controller.StartTag(notice->m_players08);
        } else if (!controller.Func1401745d0()) {
            m_notices108.Clear();
        }
    }
}

void NeSystemTag::Vote::Reset(int keep_sequence) {
    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < kPlayerCount / 2; ++j) {
            if (keep_sequence) {
                Reply& reply = m_replies00[i][j];
                int sequence = reply.m_request00.m_head.m_sequence04;
                reply = Reply();
                reply.m_request00.m_head.m_sequence04 = sequence;
            } else {
                m_replies00[i][j] = Reply();
            }
        }
    }
    m_activea8 = 0;
    m_agreedac = 0;
    m_playersb0 = 0;
    m_answeredb4 = 0;
    m_timeb8 = 0.0f;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
