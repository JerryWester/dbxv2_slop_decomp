#include "XG/Heap.h"
#include "Game/Lobby/CharaShareStateBoostDash.h"

namespace XG {
namespace Game {
namespace Lobby {

void sub_140495c10(void* obj);
void sub_140361d00(void* effect, int param);
void sub_140363bf0(void* effect);
extern "C" int sub_140488fe0(void* ctx, float val);
extern "C" void sub_14048f820(void* ctx, float val);
extern "C" void sub_1404899e0(void* ctx);
extern "C" void sub_140486c90(void* ctx, int a, int b, int c);
extern "C" Eva::EmVector* sub_1401a69a0(void* obj, Eva::EmVector* out);
extern "C" int sub_140489080(void* ctx);
extern "C" Eva::EmVector* sub_1404a4d70(Eva::EmVector* out, void* ctx);
extern "C" void sub_14048bf70(void* ctx, Eva::EmVector* vec, int flag);
extern "C" void sub_1404b5ff0(CharaShareStateBoostDash* self, float elapsed);
extern "C" void sub_1404b5df0(CharaShareStateBoostDash* self);
extern "C" int sub_140491590(LobbyCharaAction* action);
extern "C" void sub_14048c4a0(void* ctx);
extern "C" void sub_14048f810(void* ctx);
extern "C" void sub_140495e80(void* obj);
extern "C" void sub_14048b8f0(void* ctx, float val);

CharaShareStateBoostDash::~CharaShareStateBoostDash() {
    ILobbyChara* ctx = m_chara;
    if (ctx && ctx->m_unk5f8) {
        sub_140495c10(ctx->m_unk5f8);
    }
    for (int i = 0; i < 36; ++i) {
        if (m_effects[i]) {
            sub_140361d00(m_effects[i], 500);
            sub_140363bf0(m_effects[i]);
            m_effects[i] = nullptr;
        }
    }
}

void CharaShareStateBoostDash::vf02() {
    ILobbyChara* ctx = m_chara;
    if (ctx && ctx->m_unk5f8) {
        sub_140495c10(ctx->m_unk5f8);
    }
    for (int i = 0; i < 36; ++i) {
        if (m_effects[i]) {
            sub_140361d00(m_effects[i], 500);
            sub_140363bf0(m_effects[i]);
            m_effects[i] = nullptr;
        }
    }
}

void CharaShareStateBoostDash::vf01() {
    int prev = GetAction()->m_id;
    CharaStateShareBase::vf01();
    m_unk50 = 0;
    m_unk54 = 0;
    m_unk5c = 0;
    m_unk60 = prev;
    m_unk64 = m_chara->m_action630.m_speed90;
    m_unk188.m_value = 0;
    memset(m_effects, 0, sizeof(m_effects));

    if (sub_140488fe0(m_chara, -1.0f)) {
        sub_14048f820(m_chara, 0.0f);
        sub_1404899e0(m_chara);
    }
    sub_140486c90(m_chara, 10, 0, 0);

    ILobbyChara* ctx = m_chara;
    if (ctx->m_follow608) {
        Eva::EmVector tmp;
        m_vec40 = *sub_1401a69a0(ctx->m_follow608, &tmp);
    } else if (sub_140489080(ctx)) {
        Eva::EmVector tmp;
        m_vec40 = *sub_1404a4d70(&tmp, m_chara);
    }

    if (m_chara->m_unk724 == 4) {
        sub_14048bf70(m_chara, &m_vec40, 1);
    } else if (m_unk50 == 0) {
        sub_14048bf70(m_chara, &m_vec40, 0);
    }
}

// GUESS: the three states (10..12) BoostDash keeps running in.
static inline bool isDashState(int state) { return state >= 10 && state <= 12; }

int CharaShareStateBoostDash::vf03(float elapsed) {
    sub_1404b5ff0(this, elapsed);
    ILobbyChara* ctx = m_chara;
    if ((ctx->m_flags3c8 & 0x1000) && (ctx->m_flags3b4 & 0xc)) return 8;

    int result = checkInterrupt();
    if (result) {
        sub_14048f820(m_chara, 0.0f);
        return result;
    }

    if ((GetAction()->m_id == 12 && sub_140491590(GetAction())) ||
        !isDashState(GetAction()->m_id)) {
        sub_14048f820(m_chara, 0.0f);
        return CheckMovementOrIdle(0, 0);
    }

    if (GetAction()->m_id == 10 && GetAction()->m_id == 10 &&
        sub_140491590(GetAction())) {
        sub_14048c4a0(m_chara);
        sub_140486c90(m_chara, 11, 0, 0);
        m_unk50 = 0;
    }
    if (m_unk50 != 0) {
        if (m_unk58.Expired()) {
            sub_14048bf70(m_chara, &m_vec40, 1);
            m_unk50 = 0;
        }
        m_unk58.Advance(elapsed);
    }

    int done = 0;
    if (sub_140489080(m_chara) || m_chara->m_follow608) {
        if (GetAction()->m_id == 11 && !IsStickTilted(0.6f)) {
            done = 1;
            if (sub_140488fe0(m_chara, -1.0f)) sub_1404899e0(m_chara);
            sub_14048f810(m_chara);
            sub_140486c90(m_chara, 12, 0, 0);
        }
    }
    if (GetAction()->m_id == 11) {
        ILobbyChara* chara = m_chara;
        if (chara->m_unk5f8) sub_140495e80(chara->m_unk5f8);
        if (!done) sub_14048c4a0(m_chara);
    }
    sub_14048b8f0(m_chara, 1.0f);
    m_chara->m_unk940 = vf05();
    sub_14048f820(m_chara, 0.0f);
    if (GetAction()->m_id != 12) sub_1404b5df0(this);
    return 0;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
