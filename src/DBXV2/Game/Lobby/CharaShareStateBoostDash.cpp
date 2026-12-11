#include "XG/Heap.h"
#include "Game/Lobby/CharaShareStateBoostDash.h"
#include <string.h>

namespace XG {
namespace Game {
namespace Lobby {

namespace {
struct CharaContext {
    unsigned char unk000[0x3b4];
    unsigned char unk3b4;   // 0x3b4
    unsigned char unk3b5[0x13];
    unsigned int unk3c8;    // 0x3c8
    unsigned char unk3cc[0x22c];
    void* unk5f8;           // 0x5f8
    unsigned char unk600[0x08];
    void* unk608;           // 0x608
    unsigned char unk610[0xb0];
    int unk6c0;             // 0x6c0
    unsigned char unk6c4[0x60];
    int unk724;             // 0x724
    unsigned char unk728[0x218];
    float unk940;           // 0x940
};

struct StateInfo {
    unsigned char unk00[0x50];
    int unk50;              // 0x50
};
}  // namespace

void sub_140495c10(void* obj);
void sub_140361d00(void* effect, int param);
void sub_140363bf0(void* effect);
extern "C" StateInfo* sub_1404a36b0(CharaShareStateBoostDash* self);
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
extern "C" int sub_1404a3d30(CharaShareStateBoostDash* self, int a, int b);
extern "C" int sub_1404a28a0(CharaShareStateBoostDash* self, float time);
extern "C" int sub_140491590(StateInfo* state);
extern "C" void sub_14048c4a0(void* ctx);
extern "C" void sub_14048f810(void* ctx);
extern "C" void sub_140495e80(void* obj);
extern "C" void sub_14048b8f0(void* ctx, float val);

CharaShareStateBoostDash::~CharaShareStateBoostDash() {
    CharaContext* ctx = static_cast<CharaContext*>(m_unknown08);
    if (ctx && ctx->unk5f8) {
        sub_140495c10(ctx->unk5f8);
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
    CharaContext* ctx = static_cast<CharaContext*>(m_unknown08);
    if (ctx && ctx->unk5f8) {
        sub_140495c10(ctx->unk5f8);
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
    int prev = sub_1404a36b0(this)->unk50;
    CharaStateShareBase::vf01();
    m_unk50 = 0;
    m_unk54 = 0;
    m_unk5c = 0;
    m_unk60 = prev;
    m_unk64 = static_cast<CharaContext*>(m_unknown08)->unk6c0;
    m_unk188 = 0;
    memset(m_effects, 0, sizeof(m_effects));

    if (sub_140488fe0(m_unknown08, -1.0f)) {
        sub_14048f820(m_unknown08, 0.0f);
        sub_1404899e0(m_unknown08);
    }
    sub_140486c90(m_unknown08, 10, 0, 0);

    CharaContext* ctx = static_cast<CharaContext*>(m_unknown08);
    if (ctx->unk608) {
        Eva::EmVector tmp;
        m_vec40 = *sub_1401a69a0(ctx->unk608, &tmp);
    } else if (sub_140489080(ctx)) {
        Eva::EmVector tmp;
        m_vec40 = *sub_1404a4d70(&tmp, m_unknown08);
    }

    if (static_cast<CharaContext*>(m_unknown08)->unk724 == 4) {
        sub_14048bf70(m_unknown08, &m_vec40, 1);
    } else if (m_unk50 == 0) {
        sub_14048bf70(m_unknown08, &m_vec40, 0);
    }
}

// GUESS: the three states (10..12) BoostDash keeps running in.
static inline bool isDashState(int state) { return state >= 10 && state <= 12; }

// NON_MATCHING: same calls and control flow; retail keeps 0 in edi earlier
// and updates m_unk58 in memory, where this build loads it into ecx (#566).
int CharaShareStateBoostDash::vf03(float elapsed) {
    sub_1404b5ff0(this, elapsed);
    CharaContext* ctx = static_cast<CharaContext*>(m_unknown08);
    if ((ctx->unk3c8 & 0x1000) && (ctx->unk3b4 & 0xc)) return 8;

    int result = checkInterrupt();
    if (result) {
        sub_14048f820(m_unknown08, 0.0f);
        return result;
    }

    if ((sub_1404a36b0(this)->unk50 == 12 && sub_140491590(sub_1404a36b0(this))) ||
        !isDashState(sub_1404a36b0(this)->unk50)) {
        sub_14048f820(m_unknown08, 0.0f);
        return sub_1404a3d30(this, 0, 0);
    }

    int done = 0;
    if (sub_1404a36b0(this)->unk50 == 10 && sub_1404a36b0(this)->unk50 == 10 &&
        sub_140491590(sub_1404a36b0(this))) {
        sub_14048c4a0(m_unknown08);
        sub_140486c90(m_unknown08, 11, 0, 0);
        m_unk50 = 0;
    }
    if (m_unk50 != 0) {
        if (m_unk58 <= 0) {
            sub_14048bf70(m_unknown08, &m_vec40, 1);
            m_unk50 = 0;
        }
        m_unk58 -= static_cast<__int64>(elapsed * 3932160.0f);
    }

    if (sub_140489080(m_unknown08) || static_cast<CharaContext*>(m_unknown08)->unk608) {
        if (sub_1404a36b0(this)->unk50 == 11 && !sub_1404a28a0(this, 0.6f)) {
            done = 1;
            if (sub_140488fe0(m_unknown08, -1.0f)) sub_1404899e0(m_unknown08);
            sub_14048f810(m_unknown08);
            sub_140486c90(m_unknown08, 12, 0, 0);
        }
    }
    if (sub_1404a36b0(this)->unk50 == 11) {
        CharaContext* chara = static_cast<CharaContext*>(m_unknown08);
        if (chara->unk5f8) sub_140495e80(chara->unk5f8);
        if (!done) sub_14048c4a0(m_unknown08);
    }
    sub_14048b8f0(m_unknown08, 1.0f);
    static_cast<CharaContext*>(m_unknown08)->unk940 = vf05();
    sub_14048f820(m_unknown08, 0.0f);
    if (sub_1404a36b0(this)->unk50 != 12) sub_1404b5df0(this);
    return 0;
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
