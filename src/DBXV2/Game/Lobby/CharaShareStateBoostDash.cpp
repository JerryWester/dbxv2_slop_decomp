#include "XG/Heap.h"
#include "Game/Lobby/CharaShareStateBoostDash.h"
#include <string.h>

namespace XG {
namespace Game {
namespace Lobby {

namespace {
struct CharaContext {
    unsigned char unk000[0x5f8];
    void* unk5f8;           // 0x5f8
    unsigned char unk600[0x08];
    void* unk608;           // 0x608
    unsigned char unk610[0xb0];
    int unk6c0;             // 0x6c0
    unsigned char unk6c4[0x60];
    int unk724;             // 0x724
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

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
