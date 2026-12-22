#include "XG/Heap.h"
#include "XG/MapSoundSource.h"

#include <cmath>

namespace XG {

using Eva::EmVector;

namespace {

inline EmVector Sub(const EmVector& a, const EmVector& b) {
    EmVector r = a;
    r.v = _mm_sub_ps(r.v, b.v);
    return r;
}

inline EmVector Scale(float s, const EmVector& v) {
    EmVector r;
    r.v = _mm_mul_ps(_mm_set1_ps(s), v.v);
    return r;
}

inline float LengthSquared(const EmVector& v) { return v.y * v.y + v.x * v.x + v.z * v.z; }
inline float LengthX(const EmVector& v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }
inline float Dot(const EmVector& a, const EmVector& b) { return a.y * b.y + a.x * b.x + a.z * b.z; }

inline bool operator!=(const EmVector& a, const EmVector& b) {
    return a.x != b.x || a.y != b.y || a.z != b.z || a.w != b.w;
}

}  // namespace

MapSoundSource::MapSoundSource() {
    m_sound = nullptr;
    m_volume = 0.0f;
    m_flags = 0;
    m_handle = -1;
    m_owner = nullptr;
    m_node = nullptr;
}

MapSoundSource::~MapSoundSource() {}

void MapSoundSource::Clear() {
    m_handle = -1;
    m_flags = 0;
    m_owner = nullptr;
    m_node = nullptr;
}

float MapSoundSource::GetVolume(const EmVector& listener) const {
    if (!(m_flags & kFlag_Active)) {
        return 0.0f;
    }
    float far_distance = m_param.far_distance;
    if (far_distance == 0.0f) {
        return m_param.volume;
    }
    float square;
    switch (m_param.shape & 1) {
        case MapSoundParam::kShape_Sphere:
            square = LengthSquared(Sub(m_param.position, listener));
            break;
        case MapSoundParam::kShape_Plane: {
            float distance = Dot(Sub(listener, m_param.position), m_param.direction);
            square = distance * distance;
            break;
        }
        default:
            return 0.0f;
    }
    float far_square = far_distance * far_distance;
    if (square >= far_square) {
        return far_square - square;
    }
    float near_distance = m_param.near_distance;
    float volume = m_param.volume;
    if (square > near_distance * near_distance) {
        float rate = (far_distance - sqrtf(square)) / (far_distance - near_distance);
        volume *= rate * rate;
    }
    return volume;
}

void MapSoundSource::SetName(const std::string& name, const MapSoundParam& param, const MapSoundOwner* owner,
                             const MapSoundNode* node) {
    SetParam(param, owner, node);
    m_name = name;
}

void MapSoundSource::SetSound(void* sound, const MapSoundParam& param, const MapSoundOwner* owner, const MapSoundNode* node) {
    SetParam(param, owner, node);
    m_sound = sound;
}

void MapSoundSource::SetParam(const MapSoundParam& param, const MapSoundOwner* owner, const MapSoundNode* node) {
    m_name.erase();
    m_sound = nullptr;
    m_param = param;
    if (m_param.near_distance > m_param.far_distance) {
        m_param.far_distance = m_param.near_distance;
    }
    m_owner = owner;
    m_node = node;
    if (node) {
        m_owner = node->owner;
        m_param.position = node->position;
    } else if (owner) {
        m_param.position = owner->position;
    }
    m_flags |= kFlag_PositionSet | kFlag_Moved | kFlag_Unknown8;
    if (param.type == 1) {
        m_flags |= kFlag_Type1;
    }
}

void MapSoundSource::UpdateVolume(const EmVector& listener) {
    float volume = GetVolume(listener);
    if (volume <= 0.0f) {
        m_volume = 0.0f;
    } else if (volume >= 1.0f) {
        m_volume = 1.0f;
    } else {
        m_volume = volume;
    }
}

int MapSoundSource::UpdatePosition() {
    if (m_flags & kFlag_Active) {
        EmVector position;
        if (m_node) {
            position = m_node->position;
        } else if (m_owner) {
            position = m_owner->position;
        } else {
            return 1;
        }
        EmVector old = m_param.position;
        m_param.position = position;
        m_flags |= kFlag_PositionSet;
        if (old != m_param.position) {
            EmVector way;
            way.v = _mm_sub_ps(_mm_loadu_ps(&m_param.position.x), old.v);
            m_param.direction = way;
            float x = m_param.direction.x;
            float y = m_param.direction.y;
            float z = m_param.direction.z;
            float length = sqrtf(x * x + y * y + z * z);
            if (length != 0.0f) {
                _mm_storeu_ps(&m_param.direction.x, _mm_mul_ps(_mm_set1_ps(1.0f / length), m_param.direction.v));
            }
            unsigned int& flags = m_flags;
            flags |= kFlag_Moved;
        }
    }
    return 1;
}

}  // namespace XG
