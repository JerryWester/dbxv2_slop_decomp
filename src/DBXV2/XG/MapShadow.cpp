// XG::MapShadow: the light camera of the stage shadow map.
#include "XG/MapShadow.h"

#include <math.h>
#include <string.h>

#include "Eva/EmCamera.h"
#include "Eva/EmModel.h"
#include "Eva/EmObject.h"
#include "Eva/Model.h"
#include "Eva/ModelGeometry.h"
#include "Eva/ModelGeometryGroup.h"
#include "Eva/ModelMeshGroup.h"
#include "Eva/ModelMeshGroupCore.h"
#include "Eva/Skeleton.h"
#include "Game/Battle/FpfMath.h"
#include "XG/Heap.h"

// 0x1400d9620: view matrix from `eye` towards `at`.
extern "C" void MobMatrixLookAt(XG::Eva::EmMatrix* out, const XG::Eva::EmVector* eye, const XG::Eva::EmVector* at,
                                const XG::Eva::EmVector* up);

namespace XG {

using Eva::EmMathConst;
using Eva::EmMatrix;
using Eva::EmVector;

EmVector* sub_14030b230(const EmVector& input, EmVector& output, const EmMatrix& matrix);
void sub_140309230(EmMatrix* out, const EmMatrix* matrix);  // inverse of a rigid transform
void sub_140096320(EmMatrix* out, const EmMatrix* matrix);  // general inverse

namespace {

inline const float& min(const float& a, const float& b) { return b < a ? b : a; }

inline const float& max(const float& a, const float& b) { return a < b ? b : a; }

inline float LengthSquared(const EmVector& v) { return v.x * v.x + v.y * v.y + v.z * v.z; }

inline float Length(const EmVector& v) { return sqrtf(LengthSquared(v)); }

inline void Normalize(EmVector& v) {
    float length = Length(v);
    if (length != 0.0f) v.v = _mm_mul_ps(_mm_set1_ps(1.0f / length), v.v);
}

inline void SetIdentity(EmMatrix& m) {
    m.Row(0) = EmMathConst::mIdentity.Row(0);
    m.Row(1) = EmMathConst::mIdentity.Row(1);
    m.Row(2) = EmMathConst::mIdentity.Row(2);
    m.Row(3) = EmMathConst::mIdentity.Row(3);
}

inline float Dot(const EmVector& a, const EmVector& b) { return a.y * b.y + a.x * b.x + a.z * b.z; }

// The position without a homogeneous coordinate.
inline EmVector TransformPoint(EmVector p, const EmMatrix& m) {
    EmVector r;
    r.Set(p.x * m.m[0][0] + p.y * m.m[1][0] + p.z * m.m[2][0] + m.m[3][0],
          p.x * m.m[0][1] + p.y * m.m[1][1] + p.z * m.m[2][1] + m.m[3][1],
          p.x * m.m[0][2] + p.y * m.m[1][2] + p.z * m.m[2][2] + m.m[3][2],
          p.x * m.m[0][3] + p.y * m.m[1][3] + p.z * m.m[2][3] + m.m[3][3]);
    return r;
}

inline EmVector TransformVector4(EmVector p, const EmMatrix& m) {
    EmVector r;
    r.Set(p.x * m.m[0][0] + p.y * m.m[1][0] + p.z * m.m[2][0] + p.w * m.m[3][0],
          p.x * m.m[0][1] + p.y * m.m[1][1] + p.z * m.m[2][1] + p.w * m.m[3][1],
          p.x * m.m[0][2] + p.y * m.m[1][2] + p.z * m.m[2][2] + p.w * m.m[3][2],
          p.x * m.m[0][3] + p.y * m.m[1][3] + p.z * m.m[2][3] + p.w * m.m[3][3]);
    return r;
}

inline EmVector TransformCoord(EmVector p, const EmMatrix& m) {
    EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(p.y), m.r[1]), _mm_mul_ps(_mm_set1_ps(p.x), m.r[0])),
                                _mm_mul_ps(_mm_set1_ps(p.z), m.r[2])),
                     m.r[3]);
    return r;
}

inline __m128 MultiplyRow(const EmVector& row, const EmMatrix& m) {
    return _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(row.w), m.r[3]), _mm_mul_ps(_mm_set1_ps(row.z), m.r[2])),
                      _mm_add_ps(_mm_mul_ps(_mm_set1_ps(row.y), m.r[1]), _mm_mul_ps(_mm_set1_ps(row.x), m.r[0])));
}

__forceinline void Multiply(EmMatrix& out, const EmMatrix& a, const EmMatrix& b) {
    EmVector r0 = a.Row(0), r1 = a.Row(1), r2 = a.Row(2), r3 = a.Row(3);
    out.r[0] = MultiplyRow(r0, b);
    out.r[1] = MultiplyRow(r1, b);
    out.r[2] = MultiplyRow(r2, b);
    out.r[3] = MultiplyRow(r3, b);
}

inline EmMatrix Multiply(const EmMatrix& a, const EmMatrix& b) {
    EmMatrix r = a;
    return *Game::Battle::PostMultiplyMatrix(&r, &b);
}

}  // namespace

MapShadow::MapShadow() {
    m_ortho_proj_scale = 1.0f;
    m_perspective = 1;
    m_convex_count = 0;
    m_near_z = 0.0f;
    m_far_z = 0.0f;
    m_shadow_far_param = 0.0f;
    m_shadow_near = 0.0f;
    m_shadow_far = 1000.0f;
    m_sin_gamma = 1.0f;
    m_adjust_near_clip_coeff = 0.0f;
    m_adjust_near_clip_threshold = 0.85f;
    m_adjust_near_clip = 0.0f;
    m_frustum_center = EmMathConst::vZero;
    m_frustum_radius = 0.0f;
    m_light_center = EmMathConst::vZero;
}

MapShadow::~MapShadow() {}

int MapShadow::addCaster(const EmVector& position, float radius, float height) {
    EmVector p;
    sub_14030b230(position, p, m_light_view);
    float top = p.y + radius + height;
    if (top < m_receiver_min.y) return 0;
    float bottom = p.y - radius;
    if (bottom > m_receiver_max.y) return 0;
    int previous = m_convex_count - 1;
    for (int i = 0; i < m_convex_count; ++i) {
        const EmVector& a = m_convex[previous];
        const EmVector& b = m_convex[i];
        previous = i;
        EmVector edge = b - a;
        EmVector d = p - a;
        if (d.z * edge.x - d.x * edge.z > radius * b.w) return 0;
    }
    m_caster_min.x = min(p.x - radius, m_caster_min.x);
    m_caster_min.y = min(m_caster_min.y, bottom);
    m_caster_min.z = min(p.z - radius, m_caster_min.z);
    m_caster_max.x = max(p.x + radius, m_caster_max.x);
    m_caster_max.y = max(top, m_caster_max.y);
    m_caster_max.z = max(p.z + radius, m_caster_max.z);
    return 1;
}

int MapShadow::addObjectCaster(const Eva::EmObject* object, float radius, float height) {
    int result = 0;
    int groupCount = object->GetModelGroupCount();
    if (groupCount) {
        const Eva::EMO_HEADER* header = object->GetResource();
        const Eva::EMO_MODEL_GROUP_HEAD* head = reinterpret_cast<const Eva::EMO_MODEL_GROUP_HEAD*>(
            reinterpret_cast<const char*>(header) + header->model_group_offset);
        for (int i = 0; i < groupCount; ++i) {
            const Eva::EMO_MODEL_GROUP* group = head->GetGroup(i);
            int modelCount = group->model_count;
            for (int j = 0; j < modelCount; ++j) {
                const Eva::EMG_HEADER* model = group->GetModel(j);
                if (!model) continue;
                EmMatrix matrix;
                object->GetGlobalMatrix(matrix, model->node_index);
                int meshCount = model->mesh_group_count;
                for (int k = 0; k < meshCount; ++k) {
                    const Eva::EMG_MESH_GROUP* mesh = model->GetMeshGroup(k);
                    const EmVector* bounds = reinterpret_cast<const EmVector*>(&mesh->info);
                    EmVector center = TransformPoint(bounds[0], matrix);
                    EmVector corner = TransformPoint(bounds[2], matrix);
                    result |= addCaster(center, Length(corner - center), height);
                }
            }
        }
    } else {
        int nodeCount = object->GetNodeCount();
        for (int i = 0; i < nodeCount; ++i) {
            EmVector position;
            object->GetGlobalPosition(position, i);
            result |= addCaster(position, radius, height);
        }
    }
    return result;
}

int MapShadow::addSkeletonCaster(Eva::Skeleton* skeleton, const EmMatrix& world, float radius, float height) {
    int result = 0;
    int modelCount = skeleton->GetModelNum();
    if (modelCount) {
        for (int i = 0; i < modelCount; ++i) {
            const Eva::Model* model = skeleton->GetModel(i);
            if (!model) continue;
            int groupCount = model->GetGeometryGroupNum();
            for (int j = 0; j < groupCount; ++j) {
                const Eva::ModelGeometryGroup* group = model->GetGeometryGroup(j);
                if (!group) continue;
                int geometryCount = group->GetGeometryNum();
                for (int k = 0; k < geometryCount; ++k) {
                    const Eva::ModelGeometry* geometry = group->GetGeometry(k);
                    if (!geometry) continue;
                    EmMatrix matrix = Multiply(skeleton->GetNodeGlobalMatrix(geometry->GetNodeIndex()), world);
                    int meshCount = geometry->GetMeshGroupNum();
                    for (int m = 0; m < meshCount; ++m) {
                        const Eva::ModelMeshGroupCore* core = geometry->GetMeshGroup(m)->GetCore();
                        EmVector center = TransformPoint(core->vectors[0], matrix);
                        EmVector corner = TransformPoint(core->vectors[2], matrix);
                        result |= addCaster(center, Length(corner - center), height);
                    }
                }
            }
        }
    } else {
        int nodeCount = skeleton->GetNodeNum();
        for (int i = 0; i < nodeCount; ++i) {
            EmVector position = skeleton->GetNodeGlobalMatrix(i).Row(3);
            result |= addCaster(position, radius, height);
        }
    }
    return result;
}

void MapShadow::calcBegin(const Eva::EmCamera* camera, const EmVector& light_dir) {
    m_adjust_near_clip = 1.0f;
    m_light_dir = light_dir;
    Normalize(m_light_dir);
    m_shadow_far = m_shadow_far_param;
    EmVector up = camera->GetInterest() - camera->GetPosition();
    Normalize(up);
    if (!m_perspective) {
        if (fabsf(m_light_dir.y) > 0.9f) {
            up.v = EmMathConst::vX.v;
        } else {
            up.v = EmMathConst::vY.v;
        }
    } else {
        float cosine = Dot(up, m_light_dir);
        m_sin_gamma = cosine;
        if (cosine > m_adjust_near_clip_threshold) {
            m_adjust_near_clip += (cosine - m_adjust_near_clip_threshold) * m_adjust_near_clip_coeff /
                                  (1.0f - m_adjust_near_clip_threshold);
        }
        if (fabsf(cosine) > 0.99f) {
            const EmVector& axis = fabsf(m_light_dir.y) > 0.9f ? EmMathConst::vX : EmMathConst::vY;
            up.v = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(0.01f), axis.v), up.v);
            Normalize(up);
            cosine = Dot(up, m_light_dir);
        }
        m_sin_gamma = sqrtf(1.0f - cosine * cosine);
    }
    EmVector at = camera->GetPosition() + m_light_dir;
    MobMatrixLookAt(&m_light_view, &camera->GetPosition(), &at, &up);
    // The light looks along y from here on.
    EmMatrix swap;
    SetIdentity(swap);
    swap.m[1][1] = 0.0f;
    swap.m[1][2] = 1.0f;
    swap.m[2][1] = 1.0f;
    swap.m[2][2] = 0.0f;
    Multiply(m_light_view, m_light_view, swap);

    float farParam = m_shadow_far_param;
    float nearParam = m_shadow_near;
    const Eva::EmFrustum& frustum = camera->GetFrustum();
    float slope = tanf(frustum.fov_y * 0.5f);
    float distance = nearParam;
    if (frustum.far_clip >= nearParam) distance = min(frustum.far_clip, farParam);
    float aspect = frustum.aspect;
    float nearX = aspect * slope;
    float farY = distance * slope;
    float farX = aspect * farY;
    EmVector points[8];
    points[0].Set(-nearX, -slope, 1.0f, 1.0f);
    points[1].Set(nearX, -slope, 1.0f, 1.0f);
    points[2].Set(-nearX, slope, 1.0f, 1.0f);
    points[3].Set(nearX, slope, 1.0f, 1.0f);
    points[4].Set(-farX, -farY, distance, 1.0f);
    points[5].Set(farX, -farY, distance, 1.0f);
    points[6].Set(-farX, farY, distance, 1.0f);
    points[7].Set(farX, farY, distance, 1.0f);
    m_near_z = points[0].z;
    m_far_z = points[7].z;

    EmMatrix inverse = camera->GetViewMatrix();
    sub_140309230(&inverse, &inverse);
    EmMatrix toLight = Multiply(inverse, m_light_view);
    m_receiver_min.Set(100000.0f, 100000.0f, 100000.0f, 1.0f);
    m_receiver_max.Set(-100000.0f, -100000.0f, -100000.0f, 1.0f);
    for (int i = 0; i < 8; ++i) {
        EmVector p = TransformVector4(points[i], toLight);
        m_receiver_min.x = min(m_receiver_min.x, p.x);
        m_receiver_min.y = min(m_receiver_min.y, p.y);
        m_receiver_min.z = min(m_receiver_min.z, p.z);
        m_receiver_max.x = max(m_receiver_max.x, p.x);
        m_receiver_max.y = max(m_receiver_max.y, p.y);
        m_receiver_max.z = max(m_receiver_max.z, p.z);
        points[i] = p;
    }
    calcFrustumConvex(points, m_convex, m_convex_count);
    int previous = m_convex_count - 1;
    for (int i = 0; i < m_convex_count; ++i) {
        EmVector edge = m_convex[i] - m_convex[previous];
        m_convex[i].w = sqrtf(edge.x * edge.x + edge.z * edge.z);
        previous = i;
    }
    m_caster_min.Set(100000.0f, 100000.0f, 100000.0f, 1.0f);
    m_caster_max.Set(-100000.0f, -100000.0f, -100000.0f, 1.0f);
    if (m_perspective) {
        m_caster_min.y = m_receiver_min.y;
        m_caster_max.y = m_receiver_max.y;
        m_caster_min.z = m_receiver_min.z;
        m_caster_max.z = m_receiver_max.z;
    }
}

void MapShadow::calcEnd() {
    if (m_perspective) {
        m_caster_min.x = m_receiver_min.x;
        m_caster_max.x = m_receiver_max.x;
        EmVector center;
        center.v = _mm_mul_ps(_mm_add_ps(m_caster_max.v, m_caster_min.v), _mm_set1_ps(0.5f));
        EmVector size = m_caster_max - m_caster_min;
        float width = max(fabsf(m_receiver_min.x), m_receiver_max.x) * 2.0f;
        float nearClip = (sqrtf(m_near_z * m_far_z) + m_near_z) / m_sin_gamma * m_adjust_near_clip;
        float farClip = m_far_z + nearClip - m_near_z;
        float depth = farClip - nearClip;
        SetIdentity(m_projection);
        m_projection.m[2][3] = 1.0f;
        m_projection.m[3][3] = 0.0f;
        m_projection.m[0][0] = (nearClip + nearClip) * farClip / (width * nearClip);
        m_projection.m[1][1] = (nearClip + nearClip) / size.y;
        m_projection.m[2][2] = 1.0f / depth * farClip;
        m_projection.m[3][2] = -(farClip * nearClip * (1.0f / depth));
        m_frustum_center.Set(0.0f, 0.0f, depth, 1.0f);
        m_frustum_radius = Length(m_receiver_max - m_receiver_min) * 0.5f;

        EmMatrix swap;
    SetIdentity(swap);
        swap.m[1][1] = 0.0f;
        swap.m[1][2] = 0.5f;
        swap.m[2][1] = 2.0f;
        swap.m[2][2] = 0.0f;
        swap.m[3][1] = -1.0f;
        swap.m[3][2] = 0.5f;
        Multiply(m_projection, m_projection, swap);

        EmMatrix move;
    SetIdentity(move);
        move.Row(3).Set(-center.x, -center.y, nearClip - min(m_caster_min.z * 0.5f, 0.0f), -1.0f);
        move.m[3][3] = 1.0f;
        Multiply(m_view, m_light_view, move);

        EmMatrix inverse;
        sub_140096320(&inverse, &m_light_view);
        m_light_center = TransformCoord(m_frustum_center, inverse);
    } else {
        EmMatrix inverse;
        sub_140309230(&inverse, &m_light_view);
        inverse.Row(3) = EmMathConst::vW;
        EmVector center;
        float width, height, depth;
        if (m_ortho_proj_scale > 0.0f) {
            if (m_receiver_min.x < m_caster_max.x) m_caster_min.x = max(m_receiver_min.x, m_caster_min.x);
            if (m_receiver_min.z < m_caster_max.z) m_caster_min.z = max(m_receiver_min.z, m_caster_min.z);
            if (m_receiver_max.x > m_caster_min.x) m_caster_max.x = min(m_receiver_max.x, m_caster_max.x);
            if (m_receiver_max.z > m_caster_min.z) m_caster_max.z = min(m_receiver_max.z, m_caster_max.z);
            width = m_ortho_proj_scale;
            height = m_caster_max.y - m_caster_min.y;
            depth = m_ortho_proj_scale;
            center.Set(0.0f, m_caster_min.y, 0.0f, 1.0f);
        } else {
            EmVector size = m_caster_max - m_caster_min;
            width = size.x;
            height = size.y;
            depth = size.z;
            center.Set((m_caster_max.x + m_caster_min.x) * 0.5f, m_caster_min.y, (m_caster_max.z + m_caster_min.z) * 0.5f,
                       1.0f);
        }
        EmVector eye = TransformPoint(center, inverse);
        eye.v = _mm_sub_ps(eye.v, _mm_mul_ps(_mm_set1_ps(100.0f), m_light_dir.v));
        EmMatrix move;
    SetIdentity(move);
        move.m[3][0] = -eye.x;
        move.m[3][1] = -eye.y;
        move.m[3][2] = -eye.z;
        m_view = Multiply(move, m_light_view);
        EmMatrix swap;
    SetIdentity(swap);
        swap.m[1][1] = 0.0f;
        swap.m[1][2] = 1.0f;
        swap.m[2][1] = 1.0f;
        swap.m[2][2] = 0.0f;
        Multiply(m_view, m_view, swap);
        SetIdentity(m_projection);
        float farClip = height + 1000.0f;
        m_projection.m[0][0] = 2.0f / width;
        m_projection.m[1][1] = 2.0f / depth;
        m_projection.m[2][2] = 1.0f / (farClip - 0.1f);
        m_projection.m[3][2] = -0.1f / (farClip - 0.1f);
        m_frustum_radius = sqrtf(height * height + width * width + depth * depth) * 0.5f;
        m_frustum_center.Set(0.0f, 0.0f, farClip - 0.1f, 1.0f);
        EmMatrix world = m_light_view;
        sub_140096320(&world, &world);
        m_light_center = TransformCoord(m_frustum_center, world);
    }
}

void MapShadow::calcFrustumConvex(const EmVector* points, EmVector* convex, int& count) {
    if (!points || !convex) return;
    int sorted[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };
    for (int i = 0; i < 8; ++i) {
        int rank = 0;
        for (int j = 0; j < 8; ++j) {
            if (points[i].z > points[j].z || (points[i].z == points[j].z && points[j].x > points[i].x)) ++rank;
        }
        if (rank >= 8) return;
        sorted[rank] = i;
    }
    int num = 8;
    for (int i = 7; i >= 0; --i) {
        if (sorted[i] == -1) {
            for (int k = i; k < 7; ++k) sorted[k] = sorted[k + 1];
            sorted[7] = -1;
            --num;
        }
    }
    if (num <= 1 || sorted[0] == -1 || sorted[1] == -1) return;
    int hull[16];
    int* dst = hull;
    count = 0;
    for (int pass = 0; pass < 2; ++pass) {
        int step = (pass == 0) ? 1 : -1;
        int start = (pass == 0) ? 0 : (num - 1);
        int end = (pass == 0) ? num : -1;
        dst[0] = sorted[start];
        dst[1] = sorted[start + step];
        int k = 2;
        for (int idx = start + 2 * step; idx != end; idx += step) {
            int p = sorted[idx];
            while (k > 1) {
                EmVector v1 = points[dst[k - 1]] - points[dst[k - 2]];
                EmVector v2 = points[p] - points[dst[k - 2]];
                float cross = v1.x * v2.z - v1.z * v2.x;
                if (cross > 0.0f) {
                    --k;
                } else {
                    if (cross == 0.0f) --k;
                    break;
                }
            }
            dst[k++] = p;
        }
        count += k - 1;
        dst += k - 1;
    }
    for (int i = 0; i < count; ++i) convex[i] = points[hull[i]];
}

const EmVector& MapShadow::getFrustumCenter() const { return m_frustum_center; }

float MapShadow::getFrustumRadius() const { return m_frustum_radius; }

const EmMatrix& MapShadow::getProjectionMatrix() const { return m_projection; }

int MapShadow::isCullingShadow(const EmVector& position, const float& radius) const {
    return Length(m_light_center - position) > radius + m_frustum_radius;
}

}  // namespace XG
