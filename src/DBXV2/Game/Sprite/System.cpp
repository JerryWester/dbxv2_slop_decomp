#include "Game/Sprite/System.h"
#include "Game/Sprite/Sprite.h"
#include "Game/Battle/FpfMath.h"
#include "Eva/EmSprite.h"
#include "Eva/IEmSpriteBatch.h"
#include "Eva/IEmSpriteNode.h"
#include "XG/Heap.h"
#include <cstddef>

namespace XG { namespace Game { namespace Common { float GetFrameDelta(); }}}
namespace XG { namespace Game { namespace Sprite {
// Typed views of called slots whose original interface names remain unknown.
template <class R, std::size_t Slot, class... A>
static inline R invoke(void* object, A... args) {
    typedef R (__fastcall* Function)(void*, A...);
    return reinterpret_cast<Function>((*static_cast<void***>(object))[Slot])(object, args...);
}
System::System() : m_batch(nullptr) {
    m_nodes.clear();
    m_nodes.reserve(0x800);
    m_batch = Eva::IEmSpriteBatch::Instantiate(nullptr, -1, nullptr, nullptr);
}
inline System::~System() {
    Clear();
    if (m_batch != nullptr) {
        m_batch->Uninstantiate();
        m_batch = nullptr;
    }
}
void System::Clear() {
    auto last = m_nodes.end();
    for (auto it = m_nodes.begin(); it != last; ++it) (*it)->Uninstantiate();
    m_nodes.clear();
    invoke<void, 2>(m_batch, ~0u, 0);
}
void System::DrawQueued(Eva::EmDrawContext* context) {
    System* system = GetInstancePtr();
    system->m_batch->Draw(context, ~0u, 0, 1);
    system->Clear();
}
void System::QueueNode(Eva::IEmSpriteNode* node) {
    System* system = GetInstancePtr();
    Eva::IEmSpriteNode* queued = node;
    system->m_nodes.push_back(queued);
    if ((invoke<unsigned int, 42>(node) & 0x10000) == 0 &&
        invoke<void*, 19>(node) != nullptr)
        system->m_batch->SetNode(node, ~0u, 0, 0.0f);
}

typedef Eva::Sfix<Eva::SfixPolicy64> Fix;
// Kept under the existing opaque call name until its complete API is recovered.
Fix sub_140366050(Fix current, float minimum, float delta, Fix maximum, int wrap, float rate) {
    minimum = minimum > 0.0f ? minimum : 0.0f;
    if (delta < 0.0f) delta = Common::GetFrameDelta() * 60.0f;
    delta *= rate;
    Fix::Value upper = maximum.value;
    if (upper < 0) upper = 0x7fffffff00000000;
    Fix::Value advanced = current.value + static_cast<Fix::Value>(delta * 4294967296.0f);
    Fix result;
    if (wrap) {
        if (advanced >= upper)
            result.value = static_cast<Fix::Value>(minimum * 4294967296.0f) - upper + advanced;
        else result.value = advanced;
    } else {
        Fix::Value lower = static_cast<Fix::Value>(minimum * 4294967296.0f);
        result.value = advanced < lower ? lower : (advanced > upper ? upper : advanced);
    }
    return result;
}

// The query slots share a scratch buffer for vector, motion or material data.
// Use the existing value types and preserve room for the largest result.
union QueryResult {
    Eva::EmVector vector;
    Eva::EMS_MOTION motion;
    Eva::EMS_MATERIAL material;
    QueryResult() {}
};
// Output arguments are optional. Slot names and full engine interfaces remain
// unrecovered; each call below records only its observed arguments.
void sub_140365b30(Eva::EmVector* position, Eva::EmColor* color,
                  float* scale, float* origin, const Sprite* sprite, int index,
                  float positionFrame, float colorFrame, float scaleFrame) {
    void* node = sprite->GetNode(index);
    void* animation = invoke<void*, 19>(node);
    if (position) {
        Eva::EmSpriteControl* control = invoke<Eva::EmSpriteControl*, 8>(animation, 4);
        control->SetFrameFloat(positionFrame - 1.0f);
    }
    if (color) {
        Eva::EmSpriteControl* control = invoke<Eva::EmSpriteControl*, 8>(animation, 6);
        control->SetFrameFloat(colorFrame - 1.0f);
    }
    if (scale) {
        Eva::EmSpriteControl* control = invoke<Eva::EmSpriteControl*, 8>(animation, 5);
        control->SetFrameFloat(scaleFrame - 1.0f);
    }
    invoke<void, 3>(node);
    if (position) {
        Eva::EmVector value;
        invoke<void, 54>(invoke<void*, 19>(node), &value);
        _mm_storeu_ps(&position->x, value.v);
    }
    if (color) {
        Eva::EmVector value;
        invoke<void, 56>(invoke<void*, 19>(node), &value, 0);
        _mm_storeu_ps(&color->r, value.v);
    }
    if (scale) {
        QueryResult result;
        Eva::EMS_MOTION& value = result.motion;
        invoke<void, 55>(invoke<void*, 19>(node), &value);
        scale[0] = value.scale_x; scale[1] = value.scale_y;
    }
    if (origin) {
        QueryResult result;
        Eva::EMS_MOTION& value = result.motion;
        invoke<void, 55>(invoke<void*, 19>(node), &value);
        origin[0] = value.trans_scale_x; origin[1] = value.trans_scale_y;
    }
    invoke<void, 2>(node);
}

// Accumulates position, float color, scale and byte color through the first
// child chain. Byte additions intentionally wrap; this is not alpha blending.
void sub_140366110(Eva::EmVector* position, Eva::EmColor* color, float* scale,
                  unsigned char* tint, void* node, Fix positionFrame,
                  Fix colorFrame, Fix scaleFrame, int recursive) {
    if (!node) return;
    void* animation = invoke<void*, 19>(node);
    if (!animation) return;
    Fix one = Fix::FromInt(1);
    if (position) {
        Eva::EmSpriteControl* control = invoke<Eva::EmSpriteControl*, 8>(animation, 0);
        control->SetFrameFix(positionFrame - one);
    }
    if (color || tint) {
        Eva::EmSpriteControl* control = invoke<Eva::EmSpriteControl*, 8>(animation, 2);
        control->SetFrameFix(colorFrame - one);
    }
    if (scale) {
        Eva::EmSpriteControl* control = invoke<Eva::EmSpriteControl*, 8>(animation, 1);
        control->SetFrameFix(scaleFrame - one);
    }
    invoke<void, 3>(node);
    if (position) {
        Eva::EmVector value;
        invoke<void, 50>(invoke<void*, 19>(node), &value);
        _mm_storeu_ps(&position->x, _mm_add_ps(_mm_loadu_ps(&position->x), value.v));
    }
    if (color || tint) {
        Eva::EMS_MATERIAL result;
        invoke<void, 53>(invoke<void*, 19>(node), &result, 0);
        if (color) {
            color->g = result.color.g;
            color->r = result.color.r;
            color->b = result.color.b;
            color->a *= result.color.a;
        }
        if (tint) {
            const unsigned char* bytes = reinterpret_cast<const unsigned char*>(&result.fade.value);
            tint[2] += bytes[2]; tint[1] += bytes[1];
            tint[0] += bytes[0]; tint[3] += bytes[3];
        }
    }
    if (scale) {
        QueryResult result;
        Eva::EMS_MOTION& value = result.motion;
        invoke<void, 51>(invoke<void*, 19>(node), &value);
        scale[0] *= value.scale_x; scale[1] *= value.scale_y;
    }
    invoke<void, 2>(node);
    if (recursive)
        sub_140366110(position, color, scale, tint, invoke<void*, 9>(node, 0),
                     positionFrame, colorFrame, scaleFrame, recursive);
}
void sub_140365d00(Eva::EmVector* position, Eva::EmColor* color, Eva::EmVector* scale,
                  unsigned char* tint, const Sprite* sprite, int index,
                  float positionFrame, float colorFrame, float scaleFrame, int recursive) {
    void* node = sprite->GetNode(index);
    if (position) *position = Eva::EmMathConst::vZero;
    if (color) *color = Eva::EmMathConst::cOne;
    if (scale) *scale = Eva::EmMathConst::vOne;
    if (tint) *reinterpret_cast<unsigned int*>(tint) = 0;
    sub_140366110(position, color, scale ? &scale->x : nullptr, tint, node,
                 Fix::FromRaw(static_cast<Fix::Value>(positionFrame * 4294967296.0f)),
                 Fix::FromRaw(static_cast<Fix::Value>(colorFrame * 4294967296.0f)),
                 Fix::FromRaw(static_cast<Fix::Value>(scaleFrame * 4294967296.0f)), recursive);
}
void sub_140365f40(Eva::EmVector* position, Eva::EmColor* color, Eva::EmVector* scale,
                  unsigned char* tint, const Sprite* sprite, int index, int recursive) {
    void* node = sprite->GetNode(index);
    if (position) *position = Eva::EmMathConst::vZero;
    if (color) *color = Eva::EmMathConst::cOne;
    if (scale) *scale = Eva::EmMathConst::vOne;
    if (tint) *reinterpret_cast<unsigned int*>(tint) = 0;
    Fix frame = sprite->GetFrameFix();
    sub_140366110(position, color, scale ? &scale->x : nullptr, tint, node, frame, frame, frame, recursive);
}
void sub_140365e20(Eva::EmVector* rectangle, const Sprite* sprite, int index, float frame, int child) {
    void* node = sprite->GetNode(index);
    if (child >= 0 && invoke<int, 8>(node) > child) node = invoke<void*, 9>(node, child);
    void* animation = invoke<void*, 19>(node);
    Eva::EmSpriteControl* control = invoke<Eva::EmSpriteControl*, 8>(animation, 1);
    control->SetFrameFloat(frame - 1.0f);
    invoke<void, 3>(node);
    // Slot 21 returns metadata whose rectangle occupies bytes 0x24..0x33.
    const unsigned char* metadata = invoke<const unsigned char*, 21>(animation);
    _mm_storeu_ps(&rectangle->x, _mm_loadu_ps(reinterpret_cast<const float*>(metadata + 0x24)));
    QueryResult result;
    Eva::EMS_MOTION& value = result.motion;
    invoke<void, 51>(animation, &value);
    rectangle->x *= value.scale_x; rectangle->y *= value.scale_y;
    rectangle->z *= value.scale_x; rectangle->w *= value.scale_y;
    invoke<void, 2>(node);
}
template <int Lane>
static inline float component(__m128 value) {
    return _mm_cvtss_f32(_mm_shuffle_ps(value, value, Lane * 0x55));
}
Eva::EmVector* sub_140365900(Eva::EmVector* output, const Eva::EmVector* point,
                            const Eva::EmMatrix* right, const Eva::EmMatrix* left) {
    _mm_storeu_ps(&output->x, _mm_loadu_ps(&point->x));
    output->w = 1.0f;
    Eva::EmMatrix matrix = *left;
    const Eva::EmMatrix* combined = Battle::PostMultiplyMatrix(&matrix, right);
    // Row-vector transform followed by homogeneous division and viewport map.
    __m128 pointValue = _mm_loadu_ps(&output->x);
    __m128 rows[4];
    for (int i = 0; i != 4; ++i) rows[i] = _mm_loadu_ps(&combined->m[i][0]);
    float x = _mm_cvtss_f32(pointValue);
    float y = _mm_cvtss_f32(_mm_shuffle_ps(pointValue, pointValue, 0x55));
    float z = _mm_cvtss_f32(_mm_shuffle_ps(pointValue, pointValue, 0xaa));
    float w = _mm_cvtss_f32(_mm_shuffle_ps(pointValue, pointValue, 0xff));
    Eva::EmVector transformed;
    transformed.Set(x*component<0>(rows[0]) + y*component<0>(rows[1]) + z*component<0>(rows[2]) + w*component<0>(rows[3]),
                    x*component<1>(rows[0]) + y*component<1>(rows[1]) + z*component<1>(rows[2]) + w*component<1>(rows[3]),
                    x*component<2>(rows[0]) + y*component<2>(rows[1]) + z*component<2>(rows[2]) + w*component<2>(rows[3]),
                    x*component<3>(rows[0]) + y*component<3>(rows[1]) + z*component<3>(rows[2]) + w*component<3>(rows[3]));
    transformed.v = _mm_div_ps(transformed.v, _mm_shuffle_ps(transformed.v, transformed.v, 0xff));
    _mm_storeu_ps(&output->x, transformed.v);
    output->x = (output->x + 1.0f) * 0.5f;
    output->y = 0.5f - output->y * 0.5f;
    if (output->z > 1.0f) { output->x = -output->x; output->y = -output->y; }
    return output;
}
}}}
namespace XG { template class Singleton<Game::Sprite::System>; }
