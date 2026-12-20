// XG::Game::Common::CommonSceneShadow
#include "Game/Common/CommonSceneShadow.h"
#include <math.h>
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {

using Eva::EmMathConst;
using Eva::EmVector;

CommonSceneShadow::CommonSceneShadow() {
    m_ortho_proj_scale = 1.0f;
    m_perspective = 1;
    m_lispsm = 0;
    m_moving_aabb = 0;
    m_unk240 = 0;
    m_unk2f0 = 0;
    m_unk2f4 = 0;
    m_shadow_far_param = 0;
    m_shadow_near = 0;
    m_shadow_far = 1000.0f;
    m_shadow_fade = 0;
    m_shadow_height = 0;
    m_shadow_height_offset = 0;
    m_scene_aabb_min.Set(100000.0f, 100000.0f, 100000.0f, 1.0f);
    m_scene_aabb_max.Set(-100000.0f, -100000.0f, -100000.0f, 1.0f);
    m_scene_aabb_enable = 0;
    m_force_scene_min_y = 0;
    m_scene_min_y = 0;
    m_unk28 = 1.0f;
    m_adjust_near_clip_coeff = 0;
    m_adjust_near_clip_threshold = 0.85f;
    m_unk34 = 0;
    m_unk350 = 0;
    m_unk354 = 0;
    m_aabb_floor_height = -9999.0f;
    m_aabb_ceiling_height = 9999.0f;
    m_frustum_center = EmMathConst::vZero;
    m_frustum_radius = 0;
    m_light_center = EmMathConst::vZero;
    for (int i = 0; i < 8; ++i) m_corners[i] = EmMathConst::vZero;
    for (int i = 0; i < 6; ++i) m_planes[i] = EmMathConst::vZero;
}

CommonSceneShadow::~CommonSceneShadow() {
    for (unsigned int i = 0; i < m_unk358.size(); ++i) std::vector<EmVector>().swap(m_unk358[i]);
    std::vector<std::vector<EmVector> >().swap(m_unk358);
    std::vector<EmVector>().swap(m_unk370);
}

int CommonSceneShadow::isAvailable() const { return m_scene_aabb_enable && m_lispsm ? 1 : 0; }

int CommonSceneShadow::isCullingShadow(const EmVector& position, const float& radius) const {
    EmVector d = m_light_center - position;
    float distance = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    int culled = distance > radius + m_frustum_radius;
    if (culled) return culled;
    for (unsigned int i = 0; i < 6; ++i) {
        const EmVector& plane = m_planes[i];
        if (!(position.x * plane.x + position.y * plane.y + position.z * plane.z + plane.w + radius > 0.0f)) {
            return 1;
        }
    }
    return culled;
}

void CommonSceneShadow::setShadowParameter(const ShadowParam& param) {
    setShadowFar(param.shadow_near, param.shadow_far, param.shadow_fade);
    setShadowHeight(param.shadow_height, param.shadow_height_offset);
    setPerspective(param.perspective);
    setLiSPSM(param.lispsm);
    setMovingAABB(param.moving_aabb);
    setOrthoProjScale(param.ortho_proj_scale);
    setAdjustNearClipCoeff(param.adjust_near_clip_coeff);
    setAdjustNearClipThreshold(param.adjust_near_clip_threshold);
    m_scene_min_y = param.scene_min_y;
    m_force_scene_min_y = param.force_scene_min_y;
    setSceneAABB(param.scene_aabb_enable, param.scene_aabb_min, param.scene_aabb_max);
    setAABBFloorHeight(param.aabb_floor_height);
    setAABBCeilingHeight(param.aabb_ceiling_height);
}

Eva::EmMatrix& mulMatrix(Eva::EmMatrix& lhs, const Eva::EmMatrix& rhs) {
    __m128 r0 = rhs.r[0];
    __m128 r1 = rhs.r[1];
    __m128 r2 = rhs.r[2];
    __m128 r3 = rhs.r[3];
    for (int i = 0; i < 4; ++i) {
        __m128 x = _mm_set1_ps(lhs.m[i][0]);
        __m128 y = _mm_set1_ps(lhs.m[i][1]);
        __m128 z = _mm_set1_ps(lhs.m[i][2]);
        __m128 w = _mm_set1_ps(lhs.m[i][3]);
        lhs.r[i] = _mm_add_ps(_mm_add_ps(_mm_mul_ps(w, r3), _mm_mul_ps(z, r2)),
                              _mm_add_ps(_mm_mul_ps(y, r1), _mm_mul_ps(x, r0)));
    }
    return lhs;
}

Eva::EmVector& mulVectorMatrix(Eva::EmVector& v, const Eva::EmMatrix& m) {
    float x = v.x * m.m[0][0] + v.y * m.m[1][0] + v.z * m.m[2][0] + v.w * m.m[3][0];
    float y = v.x * m.m[0][1] + v.y * m.m[1][1] + v.z * m.m[2][1] + v.w * m.m[3][1];
    float z = v.x * m.m[0][2] + v.y * m.m[1][2] + v.z * m.m[2][2] + v.w * m.m[3][2];
    float w = v.x * m.m[0][3] + v.y * m.m[1][3] + v.z * m.m[2][3] + v.w * m.m[3][3];
    v.Set(x, y, z, w);
    return v;
}

void matrixLookAtLH(Eva::EmMatrix& out, const Eva::EmVector& eye, const Eva::EmVector& at, const Eva::EmVector& up) {
    Eva::EmVector zaxis = at - eye;
    float zlen = sqrtf(zaxis.x * zaxis.x + zaxis.y * zaxis.y + zaxis.z * zaxis.z);
    if (zlen != 0.0f) {
        float inv = 1.0f / zlen;
        zaxis.v = _mm_mul_ps(zaxis.v, _mm_set1_ps(inv));
    }
    Eva::EmVector xaxis;
    xaxis.Set(up.y * zaxis.z - up.z * zaxis.y,
              up.z * zaxis.x - up.x * zaxis.z,
              up.x * zaxis.y - up.y * zaxis.x,
              up.w);
    float xlen = sqrtf(xaxis.x * xaxis.x + xaxis.y * xaxis.y + xaxis.z * xaxis.z);
    if (xlen != 0.0f) {
        float inv = 1.0f / xlen;
        xaxis.v = _mm_mul_ps(xaxis.v, _mm_set1_ps(inv));
    }
    Eva::EmVector yaxis;
    yaxis.Set(zaxis.y * xaxis.z - zaxis.z * xaxis.y,
              zaxis.z * xaxis.x - zaxis.x * xaxis.z,
              zaxis.x * xaxis.y - zaxis.y * xaxis.x,
              zaxis.w);
    out.Row(0).Set(xaxis.x, yaxis.x, zaxis.x, 0.0f);
    out.Row(1).Set(xaxis.y, yaxis.y, zaxis.y, 0.0f);
    out.Row(2).Set(xaxis.z, yaxis.z, zaxis.z, 0.0f);
    out.Row(3).Set(-(eye.x * xaxis.x + eye.y * xaxis.y + eye.z * xaxis.z),
                   -(eye.x * yaxis.x + eye.y * yaxis.y + eye.z * yaxis.z),
                   -(eye.x * zaxis.x + eye.y * zaxis.y + eye.z * zaxis.z),
                   1.0f);
}

void matrixOrthoOffCenterLH(Eva::EmMatrix& out, float l, float r, float b, float t, float zn, float zf) {
    const Eva::EmMatrix& id = EmMathConst::mIdentity;
    out.Row(0) = id.Row(0);
    out.Row(1) = id.Row(1);
    out.Row(2) = id.Row(2);
    out.Row(3) = id.Row(3);
    out.m[0][0] = 2.0f / (r - l);
    out.m[1][1] = 2.0f / (t - b);
    out.m[2][2] = 1.0f / (zf - zn);
    out.m[3][0] = -(l + r) / (r - l);
    out.m[3][1] = -(b + t) / (t - b);
    out.m[3][2] = -zn / (zf - zn);
}

void calcAABB(const std::vector<Eva::EmVector>& points, Eva::EmVector& out_min, Eva::EmVector& out_max,
              const Eva::EmMatrix* transform, std::vector<Eva::EmVector>* out_transformed) {
    if (out_transformed) {
        out_transformed->clear();
        out_transformed->resize(points.size());
    }
    out_min.Set(100000.0f, 100000.0f, 100000.0f, 1.0f);
    out_max.Set(-100000.0f, -100000.0f, -100000.0f, 1.0f);
    for (unsigned int i = 0; i < points.size(); ++i) {
        Eva::EmVector p;
        p.Set(points[i].x, points[i].y, points[i].z, points[i].w);
        if (transform) {
            mulVectorMatrix(p, *transform);
            p.v = _mm_div_ps(p.v, _mm_set1_ps(p.w));
        }
        if (p.x < out_min.x) out_min.x = p.x;
        if (p.y < out_min.y) out_min.y = p.y;
        if (p.z < out_min.z) out_min.z = p.z;
        if (out_max.x < p.x) out_max.x = p.x;
        if (out_max.y < p.y) out_max.y = p.y;
        if (out_max.z < p.z) out_max.z = p.z;
        if (out_transformed) {
            (*out_transformed)[i].x = p.x;
            (*out_transformed)[i].y = p.y;
            (*out_transformed)[i].z = p.z;
            (*out_transformed)[i].w = p.w;
        }
    }
}

static inline int clipRayAxis(float denom, float numer, float& t0, float& t1) {
    if (denom > 0.0f) {
        float t = numer / denom;
        if (t > t1 + 0.002f) return 0;
        if (t > t0 + 0.002f) t0 = t;
        return 1;
    } else if (denom < 0.0f) {
        float t = numer / denom;
        if (t < t0 - 0.002f) return 0;
        if (t < t1 - 0.002f) t1 = t;
        return 1;
    }
    return numer >= 0.0f ? 1 : 0;
}

int clipRayAABB(Eva::EmVector& out_hit, const Eva::EmVector& origin, const Eva::EmVector& dir,
                const Eva::EmVector& box_min, const Eva::EmVector& box_max) {
    float t0 = 0.0f;
    float t1 = 3.402823466e+38f;
    int b0 = clipRayAxis(-dir.z, origin.z - box_min.z, t0, t1);
    int b1 = clipRayAxis(dir.z, box_max.z - origin.z, t0, t1);
    int b2 = clipRayAxis(-dir.y, origin.y - box_min.y, t0, t1);
    int b3 = clipRayAxis(dir.y, box_max.y - origin.y, t0, t1);
    int b4 = clipRayAxis(-dir.x, origin.x - box_min.x, t0, t1);
    int b5 = clipRayAxis(dir.x, box_max.x - origin.x, t0, t1);
    int hit = 0;
    if (b0 && b1 && b2 && b3 && b4 && b5) {
        if (t0 >= 0.0f) {
            out_hit.v = _mm_add_ps(origin.v, _mm_mul_ps(_mm_set1_ps(t0), dir.v));
            hit = 1;
        }
        if (t1 >= 0.0f) {
            out_hit.v = _mm_add_ps(origin.v, _mm_mul_ps(_mm_set1_ps(t1), dir.v));
            hit = 1;
        }
    }
    return hit;
}

void CommonSceneShadow::calcFrustumConvex(Eva::EmVector* points, Eva::EmVector* convex, int& count) {
    if (!points || !convex) return;
    int sorted[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };
    for (int i = 0; i < 8; ++i) {
        int rank = 0;
        for (int j = 0; j < 8; ++j) {
            if (points[i].z > points[j].z || (points[i].z == points[j].z && points[j].x > points[i].x)) {
                ++rank;
            }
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
                Eva::EmVector v1 = points[dst[k - 1]] - points[dst[k - 2]];
                Eva::EmVector v2 = points[p] - points[dst[k - 2]];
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
    for (int i = 0; i < count; ++i) {
        convex[i] = points[hull[i]];
    }
}

void extrudePolygonsToAABB(std::vector<Eva::EmVector>& out_points,
                           const std::vector<std::vector<Eva::EmVector> >& polys,
                           const Eva::EmVector& light_dir,
                           const Eva::EmVector& aabb_min,
                           const Eva::EmVector& aabb_max) {
    out_points.clear();
    Eva::EmVector centroid;
    centroid.Set(0.0f, 0.0f, 0.0f, 0.0f);
    for (unsigned int i = 0; i < polys.size(); ++i) {
        for (unsigned int j = 0; j < polys[i].size(); ++j) {
            Eva::EmVector p;
            p.Set(polys[i][j].x, polys[i][j].y, polys[i][j].z, 0.0f);
            centroid.v = _mm_add_ps(centroid.v, p.v);
            centroid.w += 1.0f;
        }
    }
    centroid.v = _mm_div_ps(centroid.v, _mm_set1_ps(centroid.w));
    centroid.w = 1.0f;

    const float eps = 0.0001f;
    for (unsigned int pass = 0; pass < 2; ++pass) {
        for (unsigned int i = 0; i < polys.size(); ++i) {
            for (unsigned int j = 0; j < polys[i].size(); ++j) {
                Eva::EmVector pt = polys[i][j];
                Eva::EmVector p1;
                p1.Set(pt.x, pt.y, pt.z, 1.0f);
                Eva::EmVector d = p1 - centroid;
                float len = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
                if (len != 0.0f) {
                    d.v = _mm_mul_ps(d.v, _mm_set1_ps(1.0f / len));
                }
                Eva::EmVector candidate = EmMathConst::vZero;
                if (pass == 1) {
                    Eva::EmVector neg_dir;
                    neg_dir.Set(-light_dir.x, -light_dir.y, -light_dir.z, -light_dir.w);
                    if (!clipRayAABB(candidate, p1, neg_dir, aabb_min, aabb_max)) continue;
                } else {
                    candidate = pt;
                }
                int unique = 1;
                for (unsigned int k = 0; k < out_points.size() && unique; ++k) {
                    const Eva::EmVector& q = out_points[k];
                    if (q.x - eps < candidate.x && candidate.x < q.x + eps &&
                        q.y - eps < candidate.y && candidate.y < q.y + eps &&
                        q.z - eps < candidate.z && candidate.z < q.z + eps &&
                        q.w - eps < candidate.w && candidate.w < q.w + eps) {
                        unique = 0;
                    }
                }
                if (unique) out_points.push_back(candidate);
            }
        }
    }
}

void buildCapPolygon(std::vector<std::vector<Eva::EmVector> >& polys,
                     std::vector<std::vector<Eva::EmVector> >& edges) {
    unsigned int base_idx = static_cast<unsigned int>(polys.size());
    if (edges.size() < 3) return;
    if (edges.size() < 3) return;
    polys.resize(base_idx + 1);
    std::vector<Eva::EmVector>& cap = polys[base_idx];
    std::vector<Eva::EmVector>& last = edges.back();
    if (last.size() < 2) return;
    cap.push_back(last[0]);
    cap.push_back(last[1]);
    edges.pop_back();
    const float eps = 0.001f;
    while (!edges.empty()) {
        Eva::EmVector tail = cap.back();
        int found_edge = -1;
        int found_v = -1;
        for (int i = static_cast<int>(edges.size()) - 1; i >= 0; --i) {
            if (edges[i].size() != 2) continue;
            for (int v = 0; v < 2; ++v) {
                const Eva::EmVector& p = edges[i][v];
                if (p.x - eps <= tail.x && tail.x <= p.x + eps &&
                    p.y - eps <= tail.y && tail.y <= p.y + eps &&
                    p.z - eps <= tail.z && tail.z <= p.z + eps) {
                    found_edge = i;
                    found_v = v;
                    break;
                }
            }
            if (found_edge >= 0) break;
        }
        if (found_edge >= 0) {
            edges[found_edge].swap(edges.back());
            cap.push_back(edges.back()[(found_v + 1) % 2]);
        }
        edges.pop_back();
    }
    if (!cap.empty()) cap.pop_back();
}

void clipPolygonByPlane(const std::vector<Eva::EmVector>& poly,
                        const Eva::EmVector& plane,
                        std::vector<Eva::EmVector>* out_poly,
                        std::vector<Eva::EmVector>* out_intersections) {
    if (poly.size() < 3 || !out_poly || !out_intersections) return;
    int outside[64];
    for (unsigned int i = 0; i < poly.size(); ++i) {
        Eva::EmVector p;
        p.Set(poly[i].x, poly[i].y, poly[i].z, 1.0f);
        float d = p.x * plane.x + p.y * plane.y + p.z * plane.z;
        outside[i] = (d > plane.w) ? 1 : 0;
    }
    for (unsigned int i = 0; i < poly.size(); ++i) {
        unsigned int next = (i + 1) % poly.size();
        if (outside[i] && outside[next]) continue;
        Eva::EmVector p0, p1;
        p0.Set(poly[i].x, poly[i].y, poly[i].z, 1.0f);
        p1.Set(poly[next].x, poly[next].y, poly[next].z, 1.0f);
        if (outside[i]) {
            Eva::EmVector dir = p1 - p0;
            float denom = dir.x * plane.x + dir.y * plane.y + dir.z * plane.z;
            if (denom != 0.0f) {
                float t = (plane.w - (p0.x * plane.x + p0.y * plane.y + p0.z * plane.z)) / denom;
                if (t >= 0.0f && t <= 1.0f) {
                    Eva::EmVector hit;
                    hit.v = _mm_add_ps(p0.v, _mm_mul_ps(dir.v, _mm_set1_ps(t)));
                    out_poly->push_back(hit);
                    out_intersections->push_back(hit);
                }
            }
            out_poly->push_back(poly[next]);
        } else if (outside[next]) {
            Eva::EmVector dir = p1 - p0;
            float denom = dir.x * plane.x + dir.y * plane.y + dir.z * plane.z;
            if (denom != 0.0f) {
                float t = (plane.w - (p0.x * plane.x + p0.y * plane.y + p0.z * plane.z)) / denom;
                if (t >= 0.0f && t <= 1.0f) {
                    Eva::EmVector hit;
                    hit.v = _mm_add_ps(p0.v, _mm_mul_ps(dir.v, _mm_set1_ps(t)));
                    out_poly->push_back(hit);
                    out_intersections->push_back(hit);
                }
            }
        } else {
            out_poly->push_back(poly[next]);
        }
    }
}

void clipBodyByPlane(std::vector<std::vector<Eva::EmVector> > polys,
                     const Eva::EmVector& plane,
                     std::vector<std::vector<Eva::EmVector> >* out_polys) {
    if (polys.empty() || !out_polys) return;
    std::vector<std::vector<Eva::EmVector> > edges;
    std::vector<std::vector<Eva::EmVector> > copy;
    copy.resize(polys.size());
    for (unsigned int i = 0; i < polys.size(); ++i) {
        copy[i] = polys[i];
    }
    Eva::EmVector plane_copy;
    plane_copy.Set(plane.x, plane.y, plane.z, plane.w);
    out_polys->resize(0);
    for (unsigned int i = 0; i < copy.size(); ++i) {
        unsigned int idx = static_cast<unsigned int>(out_polys->size());
        out_polys->resize(idx + 1);
        edges.resize(idx + 1);
        clipPolygonByPlane(copy[i], plane_copy, &(*out_polys)[idx], &edges[idx]);
        if ((*out_polys)[idx].empty()) {
            out_polys->pop_back();
            edges.pop_back();
        }
    }
    buildCapPolygon(*out_polys, edges);
    for (unsigned int i = 0; i < edges.size(); ++i) std::vector<Eva::EmVector>().swap(edges[i]);
    std::vector<std::vector<Eva::EmVector> >().swap(edges);
    for (unsigned int i = 0; i < copy.size(); ++i) std::vector<Eva::EmVector>().swap(copy[i]);
    std::vector<std::vector<Eva::EmVector> >().swap(copy);
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
