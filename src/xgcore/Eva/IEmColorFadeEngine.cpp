#include "XG/Heap.h"
#include "Eva/IEmColorFadeEngine.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmMaterialImpl.h"
#include "Eva/EmMaterialContainer.h"
#include "Eva/EmParticleEngine.h"
#include <list>
#include <string.h>
#include <string>

namespace XG {
namespace Eva {
IEmColorFadeEngine::IEmColorFadeEngine() {}
IEmColorFadeEngine::IEmColorFadeEngine(const IEmColorFadeEngine&) {}
IEmColorFadeEngine::~IEmColorFadeEngine() {}
void IEmColorFadeEngine::Uninstantiate() { delete this; }

// The names of everything below are guesses: neither exports nor RTTI name it.

// 16.16 fixed point time.
struct ColorFadeTime {
    ColorFadeTime() {}
    explicit ColorFadeTime(int v) : value(v) {}
    float ToFloat() const {
        return static_cast<float>(value & 0xffff) * (1.0f / 65536.0f) + static_cast<float>(value >> 16);
    }

    ColorFadeTime& operator+=(const ColorFadeTime& other) {
        value += other.value;
        return *this;
    }
    ColorFadeTime& operator-=(const ColorFadeTime& other) {
        value -= other.value;
        return *this;
    }

    int value;
};
inline ColorFadeTime operator*(const ColorFadeTime& a, const ColorFadeTime& b) {
    return ColorFadeTime(static_cast<int>((static_cast<__int64>(a.value) * b.value) >> 16));
}

// The file data: a header, its nodes, and the tracks of each node. All offsets
// count from the struct that holds them.
struct ECF_TRACK {
    const short* GetTimes() const {
        return times ? reinterpret_cast<const short*>(reinterpret_cast<const char*>(this) + times) : nullptr;
    }
    const float* GetValues() const {
        return values ? reinterpret_cast<const float*>(reinterpret_cast<const char*>(this) + values) : nullptr;
    }
    // The key in force at each frame, stored after the times and the values.
    const unsigned short* GetKeyTable(unsigned short frame) const {
        unsigned int offset = times + (key_count * 3 + ((key_count & 1) + frame)) * 2;
        return offset ? reinterpret_cast<const unsigned short*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }
    unsigned short FindKey(unsigned short frame) const {
        const short* key_times = GetTimes();
        if (key_count < 2) return key_count - 1;
        if (key_times[key_count - 1] < frame) return key_count - 1;
        return *GetKeyTable(frame);
    }

    unsigned char parameter;      // 0x00 color
    unsigned char component;      // 0x01
    unsigned char interpolation;  // 0x02 0: none, 1: linear
    unsigned char flags;          // 0x03 1: loop
    unsigned short duration;      // 0x04 frames
    unsigned short key_count;     // 0x06
    unsigned int times;           // 0x08
    unsigned int values;          // 0x0c
};

struct ECF_ANIMATION {
    const ECF_TRACK* GetTrack(unsigned short index) const {
        unsigned int offset = tracks && index < track_count ? tracks + index * sizeof(ECF_TRACK) : 0;
        return offset ? reinterpret_cast<const ECF_TRACK*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }

    unsigned char unk00[2];
    unsigned short track_count;  // 0x02
    unsigned int tracks;         // 0x04
};

struct ECF_NODE {
    enum { FLAG_LOOP = 1, FLAG_ALL_MATERIALS = 2 };

    const char* GetMaterialName() const {
        return material_name == 0 ? nullptr : reinterpret_cast<const char*>(this) + material_name;
    }

    float colors[3][4];           // 0x00 the last value of each scales the others
    float parameter;              // 0x30
    unsigned short flags;         // 0x34
    unsigned char unk36[2];
    short start;                  // 0x38 frames
    short end;                    // 0x3a
    unsigned char unk3c[0x20];
    unsigned int material_name;   // 0x5c
    ECF_ANIMATION animation;      // 0x60
};

struct ColorFadeEffectDescription {
    const ECF_NODE* GetNode(unsigned short index) const {
        unsigned int offset = nodes && index < node_count ? nodes + index * sizeof(ECF_NODE) : 0;
        return offset ? reinterpret_cast<const ECF_NODE*>(reinterpret_cast<const char*>(this) + offset) : nullptr;
    }

    unsigned char unk00[0xc];
    unsigned int priority;       // 0x0c
    unsigned char unk10[0xa];
    unsigned short node_count;   // 0x1a
    unsigned int nodes;          // 0x1c
};

template <class T, unsigned int Stride>
void EmParticlePool<T, Stride>::Release() {
    for (unsigned int i = 0; i < m_used; ++i) m_free[i]->~T();
    if (m_memory) {
        delete[] static_cast<char*>(m_memory);
        m_memory = nullptr;
    }
    m_items = nullptr;
    m_free = nullptr;
    m_capacity = 0;
    m_used = 0;
    m_peak = 0;
}

template <class T, unsigned int Stride>
void EmParticlePool<T, Stride>::Initialize(unsigned int capacity, void* memory) {
    Release();
    if (capacity == 0) return;
    m_capacity = capacity;
    m_used = 0;
    m_peak = 0;
    if (memory) {
        m_memory = nullptr;
        m_items = static_cast<T*>(memory);
    } else {
        m_memory = XG_NEW_ALIGNED(16) char[GetMemorySize(capacity)];
        m_items = static_cast<T*>(m_memory);
    }
    m_free = reinterpret_cast<T**>(reinterpret_cast<Item*>(m_items) + m_capacity);
    for (unsigned int i = 0; i < m_capacity; ++i) m_free[i] = getItem(i);
}

// The fade of one material, or of all.
class ColorFadeNode {
public:
    enum {
        FLAG_LOOP = 0x4,
        FLAG_STOP = 0x8,       // the tracks no longer loop
        FLAG_STARTED = 0x10,
        FLAG_FINISHED = 0x20,
        FLAG_DISABLED = 0x10000
    };

    ColorFadeNode()
        : m_data(nullptr), m_time(0), m_duration(0x10000), m_rate(0x10000), m_flags(0) {
        m_colors[0] = EmMathConst::vZero;
        m_colors[1] = EmMathConst::vZero;
        m_colors[2] = EmMathConst::vZero;
        m_parameter = EmMathConst::vZero;
    }
    virtual ~ColorFadeNode() {}

    int Initialize(const ECF_NODE* data);
    void Animate(float* values, const ECF_ANIMATION* animation, const ColorFadeTime& time);
    int IsTarget(const EmMaterial* material) const;

    int IsVisible() const { return (m_flags & (FLAG_STARTED | FLAG_DISABLED)) == FLAG_STARTED; }
    void Update(const ColorFadeTime& delta) {
        m_time += delta;
        if (m_time.value >= 0) {
            if (m_time.value >= m_duration.value) {
                if (m_flags & FLAG_LOOP)
                    m_time -= m_duration;
                else
                    m_flags |= FLAG_FINISHED;
            }
            m_flags |= FLAG_STARTED;
        }
        if (!(m_flags & FLAG_STARTED)) return;
        if (m_flags & FLAG_FINISHED) return;
        // The tracks have a length of 100 frames.
        Animate(&m_colors[0].x, &m_data->animation, m_rate * m_time * ColorFadeTime(100 << 16));
    }
    void Apply(EmDrawContext* context) const {
        EmVector a = m_colors[0];
        a.v = _mm_mul_ps(a.v, _mm_set1_ps(m_colors[0].w));
        EmVector b = m_colors[1];
        b.v = _mm_mul_ps(b.v, _mm_set1_ps(m_colors[1].w));
        EmVector c = m_colors[2];
        c.v = _mm_mul_ps(c.v, _mm_set1_ps(m_colors[2].w));
        SetFadeColor(context, a, b, c, m_parameter.x);
    }
    // The body of EmShaderContext::SetFadeColor without the update of the
    // shader constants; retail has it in line here.
    static void SetFadeColor(EmDrawContext* context, const EmVector& a, const EmVector& b, const EmVector& c,
                             float parameter) {
        EmVector* fade_color = context->m_shader_context.m_fade_color;
        fade_color[0] = a;
        fade_color[0].w = parameter;
        fade_color[1] = b;
        fade_color[2] = c;
    }

    const ECF_NODE* m_data;    // 0x10
    ColorFadeTime m_time;      // 0x18
    ColorFadeTime m_duration;  // 0x1c
    ColorFadeTime m_rate;      // 0x20
    unsigned int m_flags;      // 0x24
    EmVector m_colors[3];      // 0x30
    EmVector m_parameter;      // 0x60
};
static_assert(sizeof(ColorFadeNode) == 0x70, "ColorFadeNode size");

class ColorFadePools;

class ColorFadeEffectImpl : public ColorFadeEffect {
public:
    ColorFadeEffectImpl() : m_data(nullptr), m_pools(nullptr), m_delta(0x10000) {}
    ~ColorFadeEffectImpl() override {}

    void Update() override;
    void Draw(EmDrawContext* context) override;
    void Stop() override;
    void SetDelta(float delta) override;
    void SetEnable(int enable) override;
    float GetDelta() const override;
    int IsFinished() const override;
    int IsVisible() const override;

    int Initialize(const ColorFadeEffectDescription* data, ColorFadePools* pools);
    void Release();
    void FinishReplacedNodes(const ColorFadeEffectImpl* other);
    const ColorFadeNode* FindNode(const EmMaterial* material) const {
        for (std::list<ColorFadeNode*>::const_iterator it = m_nodes.begin(); it != m_nodes.end(); ++it) {
            const ColorFadeNode* node = *it;
            if (node->IsTarget(material)) return node;
        }
        return nullptr;
    }
    unsigned int GetPriority() const { return m_data ? m_data->priority : 0; }

    const ColorFadeEffectDescription* m_data;  // 0x08
    ColorFadePools* m_pools;                   // 0x10
    ColorFadeTime m_delta;                     // 0x18
    std::list<ColorFadeNode*> m_nodes;         // 0x20
};
static_assert(sizeof(ColorFadeEffectImpl) == 0x30, "ColorFadeEffectImpl size");

// Both pools of the engine and their locks.
class ColorFadePools {
public:
    ColorFadePools() : m_effect_lock(0), m_node_lock(0) {}

    void Initialize(const ColorFadeCounts* counts, void* memory) {
        void* effects = nullptr;
        void* nodes = nullptr;
        if (memory) {
            effects = memory;
            nodes = static_cast<char*>(memory) + EmParticlePool<ColorFadeEffectImpl>::GetMemorySize(counts->first);
        }
        m_effects.Initialize(counts->first, effects);
        m_nodes.Initialize(counts->second, nodes);
    }
    void Release() {
        m_effects.Release();
        m_nodes.Release();
    }
    ColorFadeEffectImpl* CreateEffect(const ColorFadeEffectDescription* data) {
        ColorFadeEffectImpl* effect;
        {
            EmScopedLock lock(m_effect_lock);
            effect = m_effects.Create<ColorFadeEffectImpl>();
        }
        if (effect && !effect->Initialize(data, this)) {
            DeleteEffect(effect);
            return nullptr;
        }
        return effect;
    }
    void DeleteEffect(ColorFadeEffectImpl* effect) {
        EmScopedLock lock(m_effect_lock);
        effect->Release();
        m_effects.Delete(effect);
    }
    ColorFadeNode* CreateNode(const ECF_NODE* data) {
        ColorFadeNode* node;
        {
            EmScopedLock lock(m_node_lock);
            node = m_nodes.Create<ColorFadeNode>();
        }
        if (node && !node->Initialize(data)) {
            DeleteNode(node);
            return nullptr;
        }
        return node;
    }
    void DeleteNode(ColorFadeNode* node) {
        EmScopedLock lock(m_node_lock);
        m_nodes.Delete(node);
    }

    EmParticlePool<ColorFadeEffectImpl> m_effects;  // 0x00
    EmParticlePool<ColorFadeNode> m_nodes;          // 0x30
    EmCriticalSection m_effect_lock;                // 0x60
    EmCriticalSection m_node_lock;                  // 0x88
};
static_assert(sizeof(ColorFadePools) == 0xb0, "ColorFadePools size");

class ColorFadeEngine;

// Sets the fade of a material before it is drawn, and clears it afterwards.
class ColorFadeMaterialCallback : public IEmMaterialCallbackFunctor {
public:
    ColorFadeMaterialCallback() : m_engine(nullptr), m_flags(0) {}
    int vf01(EmMaterialCallbackId) const override { return 0; }
    void Call(EmDrawContext* context, EmMaterial* material, EmMaterialCallbackId id) override;

    ColorFadeEngine* m_engine;  // 0x08
    int m_flags;                // 0x10 as given to RegisterMaterialCallbacks; not used by any reviewed code
};

class ColorFadeEngine : public IEmColorFadeEngine {
public:
    ColorFadeEngine();
    ~ColorFadeEngine() override;
    int Initialize(const ColorFadeCounts* counts, void* memory) override;
    void Finalize() override;
    ColorFadeEffect* CreateEffect(const ColorFadeEffectDescription* description) override;
    void RemoveEffect(ColorFadeEffect* effect) override;
    void ResetEffects() override;
    void StopEffects() override;
    void UpdateEffects() override;
    void DrawEffect(EmDrawContext* context) override;
    void RegisterMaterialCallbacks(EmMaterialContainer* container, int flags) override;
    void UnregisterMaterialCallbacks(EmMaterialContainer* container) override;
    unsigned int GetStorageSize(const ColorFadeCounts* counts) const override;
    int IsInitialized() const override;
    void GetUsedCounts(ColorFadeCounts* counts) const override;
    void GetPeakCounts(ColorFadeCounts* counts) const override;
    void GetCapacities(ColorFadeCounts* counts) const override;
    void SetName(const char* name) override;
    const char* GetName() const override;

    const ColorFadeNode* FindNode(const EmMaterial* material) const;

private:
    typedef std::list<ColorFadeEffectImpl*> EffectList;

    EffectList m_effects;                  // 0x08 highest priority first
    ColorFadePools m_pools;                // 0x18
    int m_initialized;                     // 0xc8
    ColorFadeMaterialCallback m_callback;  // 0xd0
    EmCriticalSection m_effect_lock;       // 0xe8
    std::string m_name;                    // 0x110
};
static_assert(sizeof(ColorFadeEngine) == 0x130, "color fade engine allocation");

// ColorFadeNode ----------------------------------------------------------------

int ColorFadeNode::Initialize(const ECF_NODE* data) {
    if (!data) return 0;
    m_data = data;
    m_time.value = -(data->start << 16);
    m_duration.value = data->end << 16;
    m_rate.value = m_duration.value > 0x10000 ? static_cast<int>(0x100000000 / (m_duration.value - 0x10000)) : 0x10000;
    m_flags = 0;
    if (m_data->flags & ECF_NODE::FLAG_LOOP) m_flags = FLAG_LOOP;
    m_colors[0].Set(m_data->colors[0][0], m_data->colors[0][1], m_data->colors[0][2], m_data->colors[0][3]);
    m_colors[1].Set(m_data->colors[1][0], m_data->colors[1][1], m_data->colors[1][2], m_data->colors[1][3]);
    m_colors[2].Set(m_data->colors[2][0], m_data->colors[2][1], m_data->colors[2][2], m_data->colors[2][3]);
    m_parameter.x = m_data->parameter;
    return 1;
}

void ColorFadeNode::Animate(float* values, const ECF_ANIMATION* animation, const ColorFadeTime& time) {
    for (unsigned short i = 0; i < animation->track_count; ++i) {
        const ECF_TRACK* track = animation->GetTrack(i);
        ColorFadeTime now = time;
        if (!(m_flags & FLAG_STOP) && (track->flags & 1)) {
            unsigned short length = track->duration > 1 ? track->duration - 1 : 1;
            if (now.value > static_cast<short>(length) << 16) {
                short loops = static_cast<short>(static_cast<short>(now.value >> 16) / length);
                now.value -= static_cast<short>(loops * static_cast<short>(length)) << 16;
            }
        }
        const short* times = track->GetTimes();
        unsigned short key = track->FindKey(static_cast<unsigned short>(now.value >> 16));
        int next = key < track->key_count - 1 ? key + 1 : key;
        ColorFadeTime key_time(times[key] << 16);
        ColorFadeTime next_time(times[next] << 16);
        const float* keys = track->GetValues();
        switch (track->interpolation) {
        case 0:
            values[track->parameter * 4 + track->component] = keys[key];
            break;
        case 1: {
            ColorFadeTime span(next_time.value - key_time.value);
            float ratio = span.value ? ColorFadeTime(now.value - key_time.value).ToFloat() / span.ToFloat() : 0.0f;
            values[track->parameter * 4 + track->component] = keys[key] * (1.0f - ratio) + keys[next] * ratio;
            break;
        }
        }
    }
}

int ColorFadeNode::IsTarget(const EmMaterial* material) const {
    if (!IsVisible()) return 0;
    if (m_data->flags & ECF_NODE::FLAG_ALL_MATERIALS) return 1;
    const char* name = m_data->GetMaterialName();
    return std::string(name ? name : "").find(material->m_name) != std::string::npos;
}

// ColorFadeEffectImpl ----------------------------------------------------------

int ColorFadeEffectImpl::Initialize(const ColorFadeEffectDescription* data, ColorFadePools* pools) {
    if (!data) return 0;
    if (!pools) return 0;
    m_data = data;
    m_pools = pools;
    for (unsigned short i = 0; i < data->node_count; ++i) {
        ColorFadeNode* node = pools->CreateNode(data->GetNode(i));
        if (!node) return 0;
        m_nodes.push_back(node);
    }
    return 1;
}

void ColorFadeEffectImpl::Release() {
    if (!m_pools) return;
    for (std::list<ColorFadeNode*>::iterator it = m_nodes.begin(); it != m_nodes.end();) {
        m_pools->DeleteNode(*it);
        it = m_nodes.erase(it);
    }
}

// Ends the nodes whose material a new effect of the same or a higher priority fades.
void ColorFadeEffectImpl::FinishReplacedNodes(const ColorFadeEffectImpl* other) {
    if (GetPriority() > other->GetPriority()) return;
    for (std::list<ColorFadeNode*>::iterator it = m_nodes.begin(); it != m_nodes.end(); ++it) {
        ColorFadeNode* node = *it;
        const char* name = node->m_data->GetMaterialName();
        if (node->m_data->flags & ECF_NODE::FLAG_ALL_MATERIALS) {
            node->m_flags |= ColorFadeNode::FLAG_FINISHED;
            continue;
        }
        if (!name) continue;
        for (std::list<ColorFadeNode*>::const_iterator jt = other->m_nodes.begin(); jt != other->m_nodes.end(); ++jt) {
            const ECF_NODE* data = (*jt)->m_data;
            const char* other_name = data->GetMaterialName();
            if ((data->flags & ECF_NODE::FLAG_ALL_MATERIALS) || (other_name && _stricmp(other_name, name) == 0)) {
                node->m_flags |= ColorFadeNode::FLAG_FINISHED;
                break;
            }
        }
    }
}

void ColorFadeEffectImpl::Update() {
    if (m_nodes.empty()) return;
    for (std::list<ColorFadeNode*>::iterator it = m_nodes.begin(); it != m_nodes.end();) {
        ColorFadeNode* node = *it;
        node->Update(m_delta);
        if (node->m_flags & ColorFadeNode::FLAG_FINISHED) {
            m_pools->DeleteNode(node);
            it = m_nodes.erase(it);
        } else {
            ++it;
        }
    }
}

void ColorFadeEffectImpl::Draw(EmDrawContext* context) {
    if (m_nodes.empty()) return;
    for (std::list<ColorFadeNode*>::iterator it = m_nodes.begin(); it != m_nodes.end(); ++it) {
        const ColorFadeNode* node = *it;
        if (node->IsVisible()) {
            node->Apply(context);
            return;
        }
    }
}

void ColorFadeEffectImpl::Stop() {
    for (std::list<ColorFadeNode*>::iterator it = m_nodes.begin(); it != m_nodes.end(); ++it) {
        ColorFadeNode* node = *it;
        node->m_flags &= ~ColorFadeNode::FLAG_LOOP;
        node->m_flags |= ColorFadeNode::FLAG_STOP;
    }
}

void ColorFadeEffectImpl::SetDelta(float delta) { m_delta.value = static_cast<int>(delta * 65536.0f); }

void ColorFadeEffectImpl::SetEnable(int enable) {
    for (std::list<ColorFadeNode*>::iterator it = m_nodes.begin(); it != m_nodes.end(); ++it) {
        ColorFadeNode* node = *it;
        if (enable)
            node->m_flags &= ~ColorFadeNode::FLAG_DISABLED;
        else
            node->m_flags |= ColorFadeNode::FLAG_DISABLED;
    }
}

float ColorFadeEffectImpl::GetDelta() const { return m_delta.ToFloat(); }
int ColorFadeEffectImpl::IsFinished() const { return m_nodes.empty(); }

int ColorFadeEffectImpl::IsVisible() const {
    for (std::list<ColorFadeNode*>::const_iterator it = m_nodes.begin(); it != m_nodes.end(); ++it)
        if ((*it)->IsVisible()) return 1;
    return 0;
}

// ColorFadeMaterialCallback ----------------------------------------------------

void ColorFadeMaterialCallback::Call(EmDrawContext* context, EmMaterial* material, EmMaterialCallbackId id) {
    switch (static_cast<int>(id)) {
    case 0:
    case 1: {
        const ColorFadeNode* node = m_engine->FindNode(material);
        if (node) node->Apply(context);
        break;
    }
    case 2:
    case 3:
        ColorFadeNode::SetFadeColor(context, EmMathConst::vZero, EmMathConst::vZero, EmMathConst::vZero, 0.0f);
        break;
    }
}

// ColorFadeEngine --------------------------------------------------------------

ColorFadeEngine::ColorFadeEngine() : m_initialized(0), m_effect_lock(0) { m_callback.m_engine = this; }
ColorFadeEngine::~ColorFadeEngine() { Finalize(); }

int ColorFadeEngine::Initialize(const ColorFadeCounts* counts, void* memory) {
    if (counts->first == 0 || counts->second == 0) return 0;
    m_pools.Initialize(counts, memory);
    m_initialized = 1;
    return 1;
}

void ColorFadeEngine::Finalize() {
    EmScopedLock lock(m_effect_lock);
    m_effects.clear();
    m_pools.Release();
    m_initialized = 0;
}

ColorFadeEffect* ColorFadeEngine::CreateEffect(const ColorFadeEffectDescription* description) {
    if (!description) return nullptr;
    ColorFadeEffectImpl* effect = m_pools.CreateEffect(description);
    if (!effect) return nullptr;
    EmScopedLock lock(m_effect_lock);
    EffectList::iterator it;
    for (it = m_effects.begin(); it != m_effects.end(); ++it) (*it)->FinishReplacedNodes(effect);
    for (it = m_effects.begin(); it != m_effects.end(); ++it) {
        const ColorFadeEffectImpl* other = *it;
        if (effect->GetPriority() >= other->GetPriority()) {
            m_effects.insert(it, effect);
            break;
        }
    }
    if (it == m_effects.end()) m_effects.push_back(effect);
    return effect;
}

void ColorFadeEngine::RemoveEffect(ColorFadeEffect* effect) {
    EmScopedLock lock(m_effect_lock);
    if (!effect) return;
    for (EffectList::iterator it = m_effects.begin(); it != m_effects.end(); ++it) {
        ColorFadeEffectImpl* item = *it;
        if (item == effect) {
            m_pools.DeleteEffect(item);
            m_effects.erase(it);
            break;
        }
    }
}

void ColorFadeEngine::ResetEffects() {
    EmScopedLock lock(m_effect_lock);
    m_effects.clear();
    m_pools.m_effects.Clear();
    m_pools.m_nodes.clear();
}

void ColorFadeEngine::StopEffects() {
    for (EffectList::iterator it = m_effects.begin(); it != m_effects.end(); ++it) (*it)->Stop();
}
void ColorFadeEngine::UpdateEffects() {
    for (EffectList::iterator it = m_effects.begin(); it != m_effects.end(); ++it) (*it)->Update();
}
void ColorFadeEngine::DrawEffect(EmDrawContext* context) {
    for (EffectList::iterator it = m_effects.begin(); it != m_effects.end(); ++it) {
        ColorFadeEffectImpl* effect = *it;
        if (effect->IsVisible()) {
            effect->Draw(context);
            break;
        }
    }
}

const ColorFadeNode* ColorFadeEngine::FindNode(const EmMaterial* material) const {
    const ColorFadeNode* node = nullptr;
    for (EffectList::const_iterator it = m_effects.begin(); it != m_effects.end(); ++it) {
        node = (*it)->FindNode(material);
        if (node) break;
    }
    return node;
}

void ColorFadeEngine::RegisterMaterialCallbacks(EmMaterialContainer* container, int flags) {
    if (!container) return;
    m_callback.m_flags = flags;
    for (int i = 0; i < container->GetSize(); ++i) {
        EmMaterial* material = container->GetMaterial(i);
        material->RegisterCallback(static_cast<EmMaterialCallbackId>(1), &m_callback);
        material->RegisterCallback(static_cast<EmMaterialCallbackId>(3), &m_callback);
    }
}
void ColorFadeEngine::UnregisterMaterialCallbacks(EmMaterialContainer* container) {
    if (!container) return;
    for (int i = 0; i < container->GetSize(); ++i) {
        EmMaterial* material = container->GetMaterial(i);
        material->UnregisterCallback(static_cast<EmMaterialCallbackId>(1), &m_callback);
        material->UnregisterCallback(static_cast<EmMaterialCallbackId>(3), &m_callback);
    }
}

unsigned int ColorFadeEngine::GetStorageSize(const ColorFadeCounts* counts) const {
    return EmParticlePool<ColorFadeEffectImpl>::GetMemorySize(counts->first) +
           EmParticlePool<ColorFadeNode>::GetMemorySize(counts->second);
}
int ColorFadeEngine::IsInitialized() const { return m_initialized; }
void ColorFadeEngine::GetUsedCounts(ColorFadeCounts* counts) const {
    counts->first = m_pools.m_effects.m_used;
    counts->second = m_pools.m_nodes.m_used;
}
void ColorFadeEngine::GetPeakCounts(ColorFadeCounts* counts) const {
    counts->first = m_pools.m_effects.m_peak;
    counts->second = m_pools.m_nodes.m_peak;
}
void ColorFadeEngine::GetCapacities(ColorFadeCounts* counts) const {
    counts->first = m_pools.m_effects.m_capacity;
    counts->second = m_pools.m_nodes.m_capacity;
}
void ColorFadeEngine::SetName(const char* name) { m_name = name; }
const char* ColorFadeEngine::GetName() const { return m_name.c_str(); }

IEmColorFadeEngine* IEmColorFadeEngine::Instantiate(const char* name, int line,
                                                 const char* file, void*) {
    return new (name, line, file) ColorFadeEngine();
}
}  // namespace Eva
}  // namespace XG
