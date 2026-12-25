#include "Game/Pe/Player.h"

#include "Game/Common/FrameTiming.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/Scene.h"
#include "Game/Common/SceneShaderParam.h"
#include "Game/Pe/Actor.h"
#include "PostFx/PostFxInterface.h"

namespace XG {

extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;
extern template class RENDERPASS_API Singleton<PostFx::PostFxInterface>;

namespace Game {

namespace Common {
void MixColor(unsigned int& color, const unsigned int& to, float rate);  // 0x1402d0c30
}
extern "C" Common::SceneShaderParam* dat_14157f5b8;

namespace Pe {

namespace {

// The keys of the tracks. They start with their frame. GUESS: names.
struct Values4 {
    float v[4];
};
struct FillKey {
    unsigned short frame;
    int use_scene;     // 0x04 the values of the scene instead of these
    unsigned int blend;  // 0x08
    float color[4];    // 0x0c
};
static_assert(sizeof(FillKey) == 0x1c, "Pe::FillKey size");
struct GradientKey {
    unsigned short frame;
    float values[8];         // 0x04
    unsigned int colors[4];  // 0x24
};
static_assert(sizeof(GradientKey) == 0x34, "Pe::GradientKey size");
struct ColorFilterKey {
    unsigned short frame;
    int use_scene;  // 0x04
    float f00;      // 0x08 named after the fields of the color filter
    float f04;
    Values4 f14;    // 0x10
    float f24;      // 0x20
    float f28;
    float f08;
    float f0c;
    float f10;      // 0x30
};
static_assert(sizeof(ColorFilterKey) == 0x34, "Pe::ColorFilterKey size");
struct EdgeKey {
    unsigned short frame;
    float values[4];   // 0x04
    float r, g, b, a;  // 0x14
};
static_assert(sizeof(EdgeKey) == 0x24, "Pe::EdgeKey size");
struct ColorFilter40Key {
    unsigned short frame;
    int unk04;
    float values[4];  // 0x08
};
struct IntKey {
    unsigned short frame;
    int value;  // 0x04
};
struct FloatKey {
    unsigned short frame;
    float value;  // 0x04
};
struct State64Key {
    unsigned short frame;
    int unk04;
    float u64;  // 0x08
    float u68;
};

inline unsigned int GetBit(unsigned int bit) {
    return 1 << bit;
}

template <class T>
inline T Min(T a, T b) {
    return a < b ? a : b;
}

template <class T>
inline T Max(T a, T b) {
    return a > b ? a : b;
}

inline unsigned int ToChannel(float value) {
    const unsigned int channel = static_cast<unsigned int>(Max(value * 255.0f, 0.0f));
    return Min(channel, 0xffu);
}

inline unsigned int ToArgb(float r, float g, float b, float a) {
    unsigned int rgb = ToChannel(r);
    rgb = rgb << 8 | ToChannel(g);
    rgb = rgb << 8 | ToChannel(b);
    Eva::EmColor32 packed(rgb);
    packed.SetA(ToChannel(a));
    return packed.value;
}

inline float Lerp(float a, float b, float rate) {
    return a + (b - a) * rate;
}

inline float Mix(float a, float b, float rest, float rate) {
    return a * rest + b * rate;
}

inline Eva::EmVector LoadUnaligned(const Eva::EmVector& v) {
    Eva::EmVector r;
    r.v = _mm_loadu_ps(&v.x);
    return r;
}

// The last key that is not behind the frame.
template <class Key>
inline unsigned short FindKey(const Key* keys, unsigned short count, unsigned short frame) {
    unsigned short index = 0;
    for (unsigned short i = 0; i < count; ++i) {
        if (frame < keys[i].frame) {
            break;
        }
        index = i;
    }
    return index;
}

template <class Key>
inline float GetRate(const Key& a, const Key& b, unsigned short frame) {
    if (a.frame < b.frame) {
        return static_cast<float>(frame - a.frame) / static_cast<float>(b.frame - a.frame);
    }
    return 0.0f;
}

// Finds the two keys around a frame and the weight of the second.
template <class Key>
inline void FindKeyPair(const Key*& a, const Key*& b, const Track* track, unsigned short frame) {
    unsigned short index = 0;
    const Key* keys = track->GetKeys<Key>();
    for (unsigned short i = 0; i < track->key_count; ++i) {
        if (frame < keys[i].frame) {
            break;
        }
        index = i;
    }
    a = &keys[index];
    const int last = track->key_count - 1;
    b = &keys[index + 1 < last ? index + 1 : last];
}

template <class Key>
inline float FindKeys(const Key*& a, const Key*& b, const Track* track, unsigned short frame) {
    FindKeyPair(a, b, track, frame);
    return GetRate(*a, *b, frame);
}

// The same with the weights of both.
template <class Key>
inline void FindKeys(const Key*& a, const Key*& b, float& rest, float& rate, const Track* track,
                     unsigned short frame) {
    FindKeyPair(a, b, track, frame);
    if (a->frame < b->frame) {
        rate = static_cast<float>(frame - a->frame) / static_cast<float>(b->frame - a->frame);
    } else {
        rate = 0.0f;
    }
    rest = 1.0f - rate;
}

// The time since the last update, one frame of the clock when it went back.
inline FrameTime GetStep(const Actor* actor) {
    const FrameTime time = actor->GetTime();
    const FrameTime last = actor->GetLastTime();
    if (time.value >= last.value) {
        return FrameTime(time.value - last.value);
    }
    return FrameTime(static_cast<int>(Common::GetNominalFrameDelta() * 60.0f * 65536.0f));
}

// GetState and UpdateState of the managers, expanded: most tracks have them in
// place (0x140799220, 0x140799430, 0x140799720, 0x140799a00), while Apply and
// the color filters call 0x140154ba0 and 0x140158670. GUESS: whether these are other
// functions or the same ones.
template <class Manager, class State>
__forceinline void ReadState(const Manager* states, State& state, unsigned int screen) {
    if (states->m_states != nullptr && screen < states->m_screen_num) {
        state = states->m_states[screen];
    }
}

template <class Manager, class State>
__forceinline void WriteState(Manager* states, const State& state, unsigned int screen) {
    if (states->m_states != nullptr && screen < states->m_screen_num) {
        states->m_states[screen] = state;
    }
}

}  // namespace

Player::Player() : m_data(nullptr), m_sampler(-1), m_actor(nullptr), m_screen(0), m_monitor(0) {}

Player::~Player() {}

void Player::Reset() {
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    Common::BgFillParam param;
    scene->GetBgFillPe(param, m_screen);
    param.enable = 0;
    scene->SetBgFillPe(param, m_screen);
    scene->EnableEffectEdge(m_actor->GetEdge(), 0);
    m_emitter.Reset();
    m_shape.Reset();
    m_data = nullptr;
}

int Player::GetScreens() {
    unsigned int types = 0;
    if (m_data != nullptr) {
        const Track* track = m_data->GetTracks();
        if (track != nullptr) {
            for (unsigned short i = 0; i < m_data->track_count; ++i, ++track) {
                types |= GetBit(track->type);
            }
        }
    }
    return types;
}

void Player::Start(const EffectData* data, unsigned int sampler, unsigned int screen) {
    m_data = data;
    m_screen = screen;
    m_emitter.Start(reinterpret_cast<const EmitterData*>(data->FindTrack(Track::TYPE_EMITTER)));
    m_sampler = sampler;
    m_shape.Start(reinterpret_cast<const ShapeData*>(data->FindTrack(Track::TYPE_SHAPE)), sampler);
}

void Player::Apply() {
    if (m_emitter.IsStarted()) {
        PostFx::PostFxStateMgrYebis* states = PostFx::PostFxInterface::GetInstancePtr()->GetYebisPostFxStateMgr();
        if (states != nullptr) {
            PostFx::PostFxState_Yebis state;
            for (unsigned int i = 0; i < states->m_screen_num; ++i) {
                states->GetState(state, 0);
                state.u0f = 1;
                states->UpdateState(state, i);
            }
        }
    }
}

void Player::Draw(Eva::EmDrawContext* context) {
    if (m_emitter.IsStarted()) {
        m_emitter.Draw(context);
    }
    if (m_shape.IsStarted()) {
        m_shape.Draw(context);
    }
}

void Player::SetActor(Actor* actor) {
    m_actor = actor;
    m_emitter.SetActor(actor);
    m_shape.SetActor(actor);
}

void Player::Update(unsigned short frame, unsigned int types) {
    if (m_data != nullptr) {
        const TrackFunction functions[Track::TYPE_NUM] = {
            &Player::UpdateState60, &Player::UpdateState64, &Player::UpdateColorFilter, &Player::UpdateColorFilter40,
            &Player::UpdateFeedback, &Player::UpdateEmitter, &Player::UpdateShape, &Player::UpdateStateC0,
            &Player::UpdateFill, &Player::UpdateEdge, &Player::UpdateGradient,
        };
        for (unsigned int i = 0; i < Track::TYPE_NUM; ++i) {
            if (types & GetBit(i)) {
                const Track* track = m_data->FindTrack(i);
                if (track != nullptr && frame >= track->start && frame < track->end) {
                    (this->*functions[i])(track, frame);
                }
            }
        }
    }
    if (types & 1 << Track::TYPE_EMITTER) {
        m_emitter.Update(GetStep(m_actor));
    }
    if (types & 1 << Track::TYPE_SHAPE) {
        m_shape.Update(GetStep(m_actor));
    }
}

// Fills the background. The last key is for the end of the effect: a loop
// stays in front of it until the actor is told to stop.
void Player::UpdateFill(const Track* track, unsigned short frame) {
    if (track->key_count < 3) {
        return;
    }
    unsigned short index = 0;
    const FillKey* keys = track->GetKeys<FillKey>();
    if (m_actor->IsLoop() && frame >= keys[track->key_count - 2].frame) {
        const short end = keys[track->key_count - 2].frame;
        frame = end;
        m_actor->SetTime(FrameTime(end << 16));
    }
    size_t first;
    size_t second;
    if (m_actor->IsStopping()) {
        first = track->key_count - 2;
        second = track->key_count - 1;
        if (frame < keys[first].frame) {
            const short start = keys[first].frame;
            frame = start;
            m_actor->SetTime(FrameTime(start << 16));
        }
    } else {
        for (unsigned short i = 0; i < track->key_count; ++i) {
            if (frame < keys[i].frame) {
                break;
            }
            index = i;
        }
        if (m_actor->IsLoop()) {
            const int last = track->key_count - 2;
            first = index < last ? index : last;
            second = index + 1 < last ? index + 1 : last;
        } else {
            const int last = track->key_count - 1;
            first = index;
            second = index + 1 < last ? index + 1 : last;
        }
    }
    const FillKey* a = &keys[first];
    const FillKey* b = &keys[second];
    const float rate = GetRate(*a, *b, frame);
    const float rest = 1.0f - rate;
    FillKey scene_key;
    const Common::SceneShaderParamRecord* record = dat_14157f5b8->GetWork(0);
    if (record != nullptr) {
        scene_key.blend = record->m_blend.value;
        scene_key.color[0] = (record->m_bg_fill_unk0c >> 16 & 0xff) * (1.0f / 255.0f);
        scene_key.color[1] = (record->m_bg_fill_unk0c >> 8 & 0xff) * (1.0f / 255.0f);
        scene_key.color[2] = (record->m_bg_fill_unk0c & 0xff) * (1.0f / 255.0f);
        scene_key.color[3] = (record->m_bg_fill_unk0c >> 24 & 0xff) * (1.0f / 255.0f);
    }
    if (a->use_scene != 0) {
        a = &scene_key;
    }
    if (b->use_scene != 0) {
        b = &scene_key;
    }
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    Common::BgFillParam param;
    scene->GetBgFillPe(param, m_screen);
    param.enable = 1;
    switch (a->blend) {
    case 0: param.blend_mode = 0; break;
    case 1: param.blend_mode = 1; break;
    case 2: param.blend_mode = 2; break;
    case 3: param.blend_mode = 3; break;
    case 4: param.blend_mode = 4; break;
    case 5: param.blend_mode = 5; break;
    case 6: param.blend_mode = 6; break;
    case 7: param.blend_mode = 7; break;
    case 8: param.blend_mode = 8; break;
    case 9: param.blend_mode = 9; break;
    default: param.blend_mode = 0; break;
    }
    param.unk0c = ToArgb(Mix(a->color[0], b->color[0], rest, rate), Mix(a->color[1], b->color[1], rest, rate),
                         Mix(a->color[2], b->color[2], rest, rate), Mix(a->color[3], b->color[3], rest, rate));
    param.mode = 0;
    scene->SetBgFillPe(param, m_screen);
}

// Fills the background with four colors.
void Player::UpdateGradient(const Track* track, unsigned short frame) {
    const GradientKey* a;
    const GradientKey* b;
    const float rate = FindKeys(a, b, track, frame);
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    Common::BgFillParam param;
    scene->GetBgFillPe(param, m_screen);
    param.enable = 1;
    param.mode = track->mode;
    switch (track->blend) {
    case 0: param.blend_mode = 0; break;
    case 1: param.blend_mode = 1; break;
    case 2: param.blend_mode = 2; break;
    case 3: param.blend_mode = 3; break;
    case 4: param.blend_mode = 4; break;
    default: param.blend_mode = 0; break;
    }
    param.f10 = Lerp(a->values[0], b->values[0], rate);
    param.f14 = Lerp(a->values[1], b->values[1], rate);
    param.f18 = Lerp(a->values[2], b->values[2], rate);
    param.f1c = Lerp(a->values[3], b->values[3], rate);
    param.f20 = Lerp(a->values[4], b->values[4], rate);
    param.f24 = Lerp(a->values[5], b->values[5], rate);
    param.f2c = Lerp(a->values[6], b->values[6], rate);
    param.f28 = Lerp(a->values[7], b->values[7], rate);
    unsigned int color = b->colors[2];
    param.color2.value = a->colors[2];
    Common::MixColor(param.color2.value, color, rate);
    color = b->colors[3];
    param.color3.value = a->colors[3];
    Common::MixColor(param.color3.value, color, rate);
    color = b->colors[0];
    param.color0.value = a->colors[0];
    Common::MixColor(param.color0.value, color, rate);
    color = b->colors[1];
    param.color1.value = a->colors[1];
    Common::MixColor(param.color1.value, color, rate);
    param.mode = 1;
    scene->SetBgFillPe(param, m_screen);
}

void Player::UpdateColorFilter(const Track* track, unsigned short frame) {
    const ColorFilterKey* a;
    const ColorFilterKey* b;
    float rest;
    float rate;
    FindKeys(a, b, rest, rate, track, frame);
    ColorFilterKey scene_key;
    const Common::SceneShaderParamRecord* record = dat_14157f5b8->GetWork(0);
    if (record != nullptr) {
        scene_key.f00 = record->m_color_filter[0];
        scene_key.f04 = record->m_color_filter[1];
        scene_key.f14 = reinterpret_cast<const Values4&>(record->m_color_filter[5]);
        scene_key.f24 = record->m_color_filter[9];
        scene_key.f28 = record->m_color_filter[10];
        scene_key.f08 = record->m_color_filter[2];
        scene_key.f0c = record->m_color_filter[3];
        scene_key.f10 = record->m_color_filter[4];
    }
    if (a->use_scene != 0) {
        a = &scene_key;
    }
    if (b->use_scene != 0) {
        b = &scene_key;
    }
    PostFx::PostFxInterface* postfx = PostFx::PostFxInterface::GetInstancePtr();
    PostFx::PostFxStateMgrYebis* states = postfx->GetYebisPostFxStateMgr();
    PostFx::PostFxColorFilterStateMgrYebis* filters = postfx->GetYebisPostFxColorFilterStateMgr();
    if (states != nullptr && filters != nullptr) {
        PostFx::PostFxState_Yebis state;
        PostFx::PostFxColorFilterState_Yebis filter;
        states->GetState(state, m_screen);
        ReadState(filters, filter, m_screen);
        state.u07 = 1;
        filter.enable = Mix(a->f00, b->f00, rest, rate);
        filter.f04 = Mix(a->f04, b->f04, rest, rate);
        filter.f14 = Mix(a->f14.v[0], b->f14.v[0], rest, rate);
        filter.f18 = Mix(a->f14.v[1], b->f14.v[1], rest, rate);
        filter.f1c = Mix(a->f14.v[2], b->f14.v[2], rest, rate);
        filter.f20 = Mix(a->f14.v[3], b->f14.v[3], rest, rate);
        filter.f24 = Mix(a->f24, b->f24, rest, rate);
        filter.f28 = Mix(a->f28, b->f28, rest, rate);
        filter.f08 = Mix(a->f08, b->f08, rest, rate);
        filter.f0c = Mix(a->f0c, b->f0c, rest, rate);
        filter.f10 = Mix(a->f10, b->f10, rest, rate);
        states->UpdateState(state, m_screen);
        WriteState(filters, filter, m_screen);
    }
}

void Player::UpdateShape(const Track* track, unsigned short) {
    if (!m_shape.IsStarted()) {
        m_shape.Start(reinterpret_cast<const ShapeData*>(track), m_sampler);
    }
}

// The edge around the characters; its color goes into the palette.
void Player::UpdateEdge(const Track* track, unsigned short frame) {
    const EdgeKey* a;
    const EdgeKey* b;
    const float rate = FindKeys(a, b, track, frame);
    Common::GameRenderPass* render_pass = Common::GameRenderPass::GetInstancePtr();
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    Common::EffectEdgeParam param;
    const unsigned int index = m_actor->GetEdge();
    Common::SceneColorPaletteManager::PaletteParam color;
    color.color = Eva::EmColor32(ToArgb(Lerp(a->r, b->r, rate), Lerp(a->g, b->g, rate), Lerp(a->b, b->b, rate),
                                        Lerp(a->a, b->a, rate)));
    render_pass->GetColorPaletteManager().SetColorPaletteParam(index + 1, color);
    scene->EnableEffectEdge(index, 1);
    scene->AssignEffectEdge(index, index);
    scene->GetEffectEdgeParam(index, param);
    param.type = index + 1;
    param.v0 = Lerp(a->values[0], b->values[0], rate);
    param.v1 = Lerp(a->values[1], b->values[1], rate);
    param.v2 = Lerp(a->values[2], b->values[2], rate);
    param.v3 = Lerp(a->values[3], b->values[3], rate);
    scene->SetEffectEdgeParam(index, param);
}

void Player::UpdateColorFilter40(const Track* track, unsigned short frame) {
    const ColorFilter40Key* a;
    const ColorFilter40Key* b;
    float rest;
    float rate;
    FindKeys(a, b, rest, rate, track, frame);
    PostFx::PostFxInterface* postfx = PostFx::PostFxInterface::GetInstancePtr();
    PostFx::PostFxStateMgrYebis* states = postfx->GetYebisPostFxStateMgr();
    PostFx::PostFxColorFilterStateMgrYebis* filters = postfx->GetYebisPostFxColorFilterStateMgr();
    if (states != nullptr && filters != nullptr) {
        PostFx::PostFxState_Yebis state;
        PostFx::PostFxColorFilterState_Yebis filter;
        states->GetState(state, m_screen);
        ReadState(filters, filter, m_screen);
        state.u07 = 1;
        filter.f40 = Mix(a->values[0], b->values[0], rest, rate);
        filter.f44 = Mix(a->values[1], b->values[1], rest, rate);
        filter.f48 = Mix(a->values[2], b->values[2], rest, rate);
        filter.f4c = Mix(a->values[3], b->values[3], rest, rate);
        states->UpdateState(state, m_screen);
        WriteState(filters, filter, m_screen);
    }
}

void Player::UpdateFeedback(const Track* track, unsigned short frame) {
    const IntKey* keys = track->GetKeys<IntKey>();
    const IntKey& key = keys[FindKey(keys, track->key_count, frame)];
    PostFx::PostFxStateMgrYebis* states = PostFx::PostFxInterface::GetInstancePtr()->GetYebisPostFxStateMgr();
    if (states != nullptr) {
        PostFx::PostFxState_Yebis state;
        ReadState(states, state, m_screen);
        state.feedback_enable = key.value != 0;
        WriteState(states, state, m_screen);
    }
}

void Player::UpdateStateC0(const Track* track, unsigned short frame) {
    const FloatKey* a;
    const FloatKey* b;
    float rest;
    float rate;
    FindKeys(a, b, rest, rate, track, frame);
    PostFx::PostFxStateMgrYebis* states = PostFx::PostFxInterface::GetInstancePtr()->GetYebisPostFxStateMgr();
    if (states != nullptr) {
        PostFx::PostFxState_Yebis state;
        ReadState(states, state, m_screen);
        state.u08 = 1;
        state.uc0 = Mix(a->value, b->value, rest, rate);
        WriteState(states, state, m_screen);
    }
}

void Player::UpdateEmitter(const Track*, unsigned short) {
    int step;
    if (m_actor->GetTime().value >= m_actor->GetLastTime().value) {
        step = m_actor->GetTime().value - m_actor->GetLastTime().value;
    } else {
        step = static_cast<int>(Common::GetNominalFrameDelta() * (60.0f * 65536.0f));
    }
    if (step > 0) {
        m_emitter.Emit();
    }
}

void Player::UpdateState60(const Track* track, unsigned short frame) {
    const FloatKey* a;
    const FloatKey* b;
    float rest;
    float rate;
    FindKeys(a, b, rest, rate, track, frame);
    PostFx::PostFxStateMgrYebis* states = PostFx::PostFxInterface::GetInstancePtr()->GetYebisPostFxStateMgr();
    if (states != nullptr) {
        PostFx::PostFxState_Yebis state;
        ReadState(states, state, m_screen);
        state.u04 = 1;
        state.u48 = 0;
        state.u50 = LoadUnaligned(m_actor->GetPosition()) +
                    Eva::EmVector(track->offset[0], track->offset[1], track->offset[2], 0.0f);
        state.u60 = Mix(a->value, b->value, rest, rate);
        WriteState(states, state, m_screen);
    }
}

void Player::UpdateState64(const Track* track, unsigned short frame) {
    const State64Key* a;
    const State64Key* b;
    float rest;
    float rate;
    FindKeys(a, b, rest, rate, track, frame);
    PostFx::PostFxStateMgrYebis* states = PostFx::PostFxInterface::GetInstancePtr()->GetYebisPostFxStateMgr();
    if (states != nullptr) {
        PostFx::PostFxState_Yebis state;
        ReadState(states, state, m_screen);
        state.u05 = 1;
        state.u64 = Mix(a->u64, b->u64, rest, rate);
        state.u68 = Mix(a->u68, b->u68, rest, rate);
        WriteState(states, state, m_screen);
    }
}

}  // namespace Pe
}  // namespace Game
}  // namespace XG
