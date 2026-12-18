#include "Game/Battle/ShenronErodeBreakEffect.h"

#include <cmath>
#include <emmintrin.h>
#include "Game/Common/FrameTiming.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Menu {
void sub_1402c7560(OggyBase* oggy, int index, int value);
}

namespace Battle {

struct BreakEffectVfxParam {
    BreakEffectVfxParam()
        : m_id(0),
          m_owner(nullptr),
          m_pos(Eva::EmMathConst::vW),
          m_up(Eva::EmMathConst::vY),
          m_dir(Eva::EmMathConst::vW),
          m_scale(Eva::EmMathConst::vOne),
          m_unk50(0),
          m_unk54(0.0f),
          m_unk58(0),
          m_unk5c(0),
          m_unk60(0),
          m_unk64(-1),
          m_unk68(0) {
        m_unk70.v = _mm_castsi128_ps(_mm_setzero_si128());
    }

    int m_id;                // +0x00
    int m_pad04;             // +0x04
    Vfx::IVfxOwner* m_owner; // +0x08
    Eva::EmVector m_pos;     // +0x10
    Eva::EmVector m_up;      // +0x20
    Eva::EmVector m_dir;     // +0x30
    Eva::EmVector m_scale;   // +0x40
    int m_unk50;             // +0x50
    float m_unk54;           // +0x54
    unsigned short m_unk58;  // +0x58
    unsigned short m_pad5a;  // +0x5a
    int m_unk5c;             // +0x5c
    int m_unk60;             // +0x60
    int m_unk64;             // +0x64
    int m_unk68;             // +0x68
    int m_pad6c;             // +0x6c
    Eva::EmVector m_unk70;   // +0x70
};
static_assert(sizeof(BreakEffectVfxParam) == 0x80, "BreakEffectVfxParam size");

struct BreakEffectVfxManager {
    void Stop(Vfx::IVfxOwner* owner, unsigned int mask, int arg3);                                 // 0x140963930
    void Play(const BreakEffectVfxParam* param, int group, int sub_id, int stop_flag, int a5, int a6);  // 0x140965080
};
extern BreakEffectVfxManager* g_141568368;

struct BreakEffectStageView {
    void sub_1400b9180();
};
extern BreakEffectStageView* g_14157f168;
extern void* g_1415827e8;

ShenronErodeBreakEffect::ShenronErodeBreakEffect(ShenronErodeBreakObject* object)
    : Menu::OggyBase(1, 10),
      m_object1e0(object),
      m_vfxOwner1e8(nullptr),
      m_vfxOwner1f0(nullptr),
      m_vfxOwner1f8(nullptr),
      m_erodeStarting200(0),
      m_erodeDelay204(0.0f),
      m_erodeLooping208(0),
      m_breakRequested20c(0),
      m_breakDelay210(0.0f) {
    m_vfxOwner1e8 = new (nullptr, -1, nullptr) ShenronErodeVfxOwner(object);
    m_vfxOwner1f0 = new (nullptr, -1, nullptr) ShenronErodeVfxOwner(object);
    m_vfxOwner1f8 = new (nullptr, -1, nullptr) ShenronErodeVfxOwner(object);
    sub_1402c75d0(7);
    Menu::sub_1402c7560(this, 0x17, 0);
}

ShenronErodeBreakEffect::~ShenronErodeBreakEffect() {
    vf04();
    if (m_vfxOwner1e8 != nullptr) {
        delete m_vfxOwner1e8;
        m_vfxOwner1e8 = nullptr;
    }
    if (m_vfxOwner1f0 != nullptr) {
        delete m_vfxOwner1f0;
        m_vfxOwner1f0 = nullptr;
    }
    if (m_vfxOwner1f8 != nullptr) {
        delete m_vfxOwner1f8;
        m_vfxOwner1f8 = nullptr;
    }
    for (std::list<void*>::iterator it = m_list08.begin(); it != m_list08.end(); ) {
        static_cast<Job::HandlePrefix*>(*it)->Detach();
        it = m_list08.erase(it);
    }
}

static __forceinline __m128 SetW(__m128 v, float w) {
    float z = _mm_cvtss_f32(_mm_shuffle_ps(v, v, 0xaa));
    float y = _mm_cvtss_f32(_mm_shuffle_ps(v, v, 0x55));
    float x = _mm_cvtss_f32(v);
    return _mm_set_ps(w, z, y, x);
}

static __forceinline float Len3(__m128 v) {
    float x = _mm_cvtss_f32(v);
    float y = _mm_cvtss_f32(_mm_shuffle_ps(v, v, 0x55));
    float z = _mm_cvtss_f32(_mm_shuffle_ps(v, v, 0xaa));
    return std::sqrt(y * y + x * x + z * z);
}

void ShenronErodeBreakEffect::SpawnHitEffects(Vfx::IVfxOwner* owner,
                                              Eva::EmVector pos,
                                              const Eva::EmVector& up,
                                              const ShenronBreakHitEffectTable* table) {
    if (g_1415827e8 == nullptr) {
        return;
    }
    __m128 posV = pos.v;
    g_14157f168->sub_1400b9180();
    for (int i = 0; i < 3; ++i) {
        const ShenronBreakHitEffectEntry& entry = table->m_entries10[i];
        if (entry.m_vfxId00 < 0) {
            continue;
        }
        BreakEffectVfxParam param;
        param.m_up.v = up.v;
        param.m_pos.v = posV;
        param.m_id = entry.m_vfxId00;
        param.m_owner = owner;
        if (entry.m_group04 == 0 && (entry.m_vfxId00 == 20 || entry.m_vfxId00 == 21)) {
            param.m_id = entry.m_vfxId00 + 35;
        }
        g_141568368->Play(&param, entry.m_group04, entry.m_subId02, 0, -1, -1);
    }
}

void ShenronErodeBreakEffect::vf04() {
    Common::OggyBase::vf04();
    StopErodeEffect();
    StopBreakEffect();
}

void ShenronErodeBreakEffect::StopBreakEffect() {
    BreakEffectVfxManager* mgr = g_141568368;
    if (mgr != nullptr && m_vfxOwner1f8 != nullptr) {
        mgr->Stop(m_vfxOwner1f8, 0xffffffffu, -1);
    }
    m_breakRequested20c = 0;
}

void ShenronErodeBreakEffect::StopErodeEffect() {
    BreakEffectVfxManager* mgr = g_141568368;
    if (mgr != nullptr) {
        if (m_vfxOwner1e8 != nullptr) {
            mgr->Stop(m_vfxOwner1e8, 0xffffffffu, -1);
        }
        if (m_vfxOwner1f0 != nullptr) {
            mgr->Stop(m_vfxOwner1f0, 0xffffffffu, -1);
        }
        m_erodeStarting200 = 0;
        m_erodeDelay204 = 0.0f;
        m_erodeLooping208 = 0;
    }
}

void ShenronErodeBreakEffect::vf03() {
    Common::OggyBase::vf03();
}

void ShenronErodeBreakEffect::RequestBreakEffect() {
    m_breakRequested20c = 1;
}

void ShenronErodeBreakEffect::StartErodeEffect() {
    if (m_object1e0 == nullptr || m_erodeStarting200 != 0) {
        return;
    }
    __m128 pos = m_object1e0->GetPos().v;
    __m128 dir = m_object1e0->GetDir().v;

    BreakEffectVfxParam param;
    param.m_pos.v = SetW(pos, 1.0f);

    __m128 up = SetW(dir, 0.0f);
    param.m_up.v = up;
    float len = Len3(up);
    if (len != 0.0f) {
        param.m_up.v = _mm_mul_ps(_mm_set1_ps(1.0f / len), up);
    }
    param.m_id = 0xd2;
    param.m_owner = m_vfxOwner1e8;
    if (g_141568368 != nullptr) {
        g_141568368->Play(&param, 0, 6, 0, -1, -1);
    }
    m_erodeStarting200 = 1;
    m_erodeDelay204 = 148.0f / Common::GetNominalFrameRate();
}

void ShenronErodeBreakEffect::vf09(float elapsed) {
    if (m_erodeStarting200 != 0) {
        if (m_erodeDelay204 > 0.0f) {
            m_erodeDelay204 -= elapsed;
        } else {
            __m128 pos = m_object1e0->GetPos().v;
            __m128 dir = m_object1e0->GetDir().v;

            BreakEffectVfxParam param;
            param.m_pos.v = SetW(pos, 1.0f);

            __m128 up = SetW(dir, 0.0f);
            param.m_up.v = up;
            float len = Len3(up);
            if (len != 0.0f) {
                param.m_up.v = _mm_mul_ps(_mm_set1_ps(1.0f / len), up);
            }
            param.m_id = 0xd4;
            param.m_owner = m_vfxOwner1f0;
            if (g_141568368 != nullptr) {
                g_141568368->Play(&param, 0, 6, 0, -1, -1);
            }
            m_erodeStarting200 = 0;
            m_erodeDelay204 = 0.0f;
            m_erodeLooping208 = 1;
            m_breakDelay210 = 42.0f / Common::GetNominalFrameRate();
        }
    }

    if (m_breakRequested20c != 0 && m_erodeLooping208 != 0 && m_breakDelay210 <= 0.0f && m_object1e0 != nullptr) {
        __m128 pos = m_object1e0->GetPos().v;
        __m128 dir = m_object1e0->GetDir().v;

        BreakEffectVfxParam param;
        param.m_pos.v = SetW(pos, 1.0f);

        __m128 up = SetW(dir, 0.0f);
        param.m_up.v = up;
        float len = Len3(up);
        if (len != 0.0f) {
            param.m_up.v = _mm_mul_ps(_mm_set1_ps(1.0f / len), up);
        }
        param.m_id = 0xd8;
        param.m_owner = m_vfxOwner1f8;
        if (g_141568368 != nullptr) {
            g_141568368->Play(&param, 0, 6, 0, -1, -1);
            m_object1e0->SetEffectState(1, 3);
        }
        m_breakRequested20c = 0;
    }

    float next = m_breakDelay210 - elapsed;
    m_breakDelay210 = (next > 0.0f) ? next : 0.0f;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
