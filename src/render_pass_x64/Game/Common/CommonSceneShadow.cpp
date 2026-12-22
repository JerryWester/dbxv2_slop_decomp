// XG::Game::Common::CommonSceneShadow
#include "Game/Common/CommonSceneShadow.h"
#include "RenderPass/OrthoMatrix.h"
#include <math.h>
#include <algorithm>
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {

using Eva::EmMathConst;
using Eva::EmVector;

namespace {

// The point lists hold plain Vector4s; the arithmetic uses EmVector.
inline float dot3(const EmVector& a, const EmVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline ShadowPoint toPoint(const EmVector& v) {
    ShadowPoint r;
    _mm_storeu_ps(&r.x, v.v);
    return r;
}

}  // namespace

// Releases the memory of a point list.
void freePoints(std::vector<ShadowPoint>& points) {
    std::vector<ShadowPoint>().swap(points);
}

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
    for (unsigned int i = 0; i < m_unk358.size(); ++i) std::vector<ShadowPoint>().swap(m_unk358[i]);
    std::vector<std::vector<ShadowPoint> >().swap(m_unk358);
    std::vector<ShadowPoint>().swap(m_unk370);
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
    setForce_sceneMin_Y(param.force_scene_min_y, param.scene_min_y);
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
    RenderPass::SetOrthoOffCenterLH(out, l, r, b, t, zn, zf);
}

void calcAABB(const std::vector<ShadowPoint>& points, Eva::EmVector& out_min, Eva::EmVector& out_max,
              const Eva::EmMatrix* transform, std::vector<ShadowPoint>* out_transformed) {
    if (out_transformed) {
        freePoints(*out_transformed);
        out_transformed->resize(points.size());
    }
    out_min.Set(100000.0f, 100000.0f, 100000.0f, 1.0f);
    out_max.Set(-100000.0f, -100000.0f, -100000.0f, 1.0f);
    for (unsigned int i = 0; i < points.size(); ++i) {
        Eva::EmVector p;
        p.Set(points[i].x, points[i].y, points[i].z, points[i].w);
        if (transform) {
            p = mulVectorMatrix(p, *transform);
            p.v = _mm_div_ps(p.v, _mm_set1_ps(p.w));
        }
        out_min.x = (std::min)(out_min.x, p.x);
        out_min.y = (std::min)(out_min.y, p.y);
        out_min.z = (std::min)(out_min.z, p.z);
        out_max.x = (std::max)(out_max.x, p.x);
        out_max.y = (std::max)(out_max.y, p.y);
        out_max.z = (std::max)(out_max.z, p.z);
        if (out_transformed) {
            (*out_transformed)[i].Set(p.x, p.y, p.z, p.w);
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

// Adds a point unless the list already has one at that place.
static inline void addUniquePoint(std::vector<ShadowPoint>& points, ShadowPoint p) {
    const float eps = 0.0001f;
    int unique = 1;
    for (unsigned int i = 0; i < points.size() && unique; ++i) {
        const ShadowPoint& q = points[i];
        unique = !(q.x - eps < p.x && p.x < q.x + eps && q.y - eps < p.y && p.y < q.y + eps &&
                   q.z - eps < p.z && p.z < q.z + eps && q.w - eps < p.w && p.w < q.w + eps);
    }
    if (unique) points.push_back(p);
}

void extrudePolygonsToAABB(std::vector<ShadowPoint>& out_points,
                           const std::vector<std::vector<ShadowPoint> >& polys,
                           const Eva::EmVector& light_dir,
                           const Eva::EmVector& aabb_min,
                           const Eva::EmVector& aabb_max) {
    freePoints(out_points);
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

    for (unsigned int pass = 0; pass < 2; ++pass) {
        for (unsigned int i = 0; i < polys.size(); ++i) {
            for (unsigned int j = 0; j < polys[i].size(); ++j) {
                ShadowPoint pt = polys[i][j];
                Eva::EmVector p1;
                p1.Set(pt.x, pt.y, pt.z, 1.0f);
                Eva::EmVector hit = p1 - centroid;
                float len = sqrtf(hit.x * hit.x + hit.y * hit.y + hit.z * hit.z);
                if (len != 0.0f) {
                    hit.v = _mm_mul_ps(hit.v, _mm_set1_ps(1.0f / len));
                }
                hit = EmMathConst::vZero;
                if (pass == 1) {
                    Eva::EmVector neg_dir;
                    neg_dir.Set(-light_dir.x, -light_dir.y, -light_dir.z, -light_dir.w);
                    if (clipRayAABB(hit, p1, neg_dir, aabb_min, aabb_max)) addUniquePoint(out_points, toPoint(hit));
                } else if (pass == 0) {
                    addUniquePoint(out_points, pt);
                }
            }
        }
    }
}

// Finds the end point of a segment that is at p. Returns its index or -1.
static inline int findSamePoint(const std::vector<ShadowPoint>& points, const ShadowPoint& p) {
    const float eps = 0.001f;
    for (unsigned int i = 0; i < points.size(); ++i) {
        const ShadowPoint& q = points[i];
        if (q.x - eps <= p.x && p.x <= q.x + eps && q.y - eps <= p.y && p.y <= q.y + eps &&
            q.z - eps <= p.z && p.z <= q.z + eps) {
            return i;
        }
    }
    return -1;
}

void swapPoints(std::vector<ShadowPoint>* a, std::vector<ShadowPoint>* b);

// Moves the segment that touches p to the end of the list. Returns which of
// its two points is at p, or -1.
static inline int findSamePointAndSwapWithLast(std::vector<std::vector<ShadowPoint> >& edges, ShadowPoint p) {
    if (edges.size() < 1) return -1;
    for (int i = static_cast<int>(edges.size()); i > 0; --i) {
        std::vector<ShadowPoint>& edge = edges[i - 1];
        if (edge.size() == 2) {
            int found = findSamePoint(edge, p);
            if (found >= 0) {
                swapPoints(&edge, &edges.back());
                return found;
            }
        }
    }
    return -1;
}

// Joins the cut segments to the polygon that closes the clipped body.
// The shipped code shrinks the list to one entry before the second size
// check, so it always returns there and never adds the polygon.
void buildCapPolygon(std::vector<std::vector<ShadowPoint> >& polys,
                     std::vector<std::vector<ShadowPoint> >& edges) {
    unsigned int base_idx = static_cast<unsigned int>(polys.size());
    if (edges.size() < 3) return;
    edges.resize(1);
    if (edges.size() < 3) return;
    polys.resize(base_idx + 1);
    std::vector<ShadowPoint>& cap = polys[base_idx];
    std::vector<ShadowPoint>& last = edges[edges.size() - 1];
    if (last.size() < 2) return;
    cap.push_back(last[0]);
    cap.push_back(last[1]);
    edges.pop_back();
    while (edges.size() > 0) {
        int found = findSamePointAndSwapWithLast(edges, cap[static_cast<int>(cap.size()) - 1]);
        if (found >= 0) {
            cap.push_back(edges[static_cast<int>(edges.size()) - 1][(found + 1) % 2]);
        }
        edges.pop_back();
    }
    cap.pop_back();
}

void clipPolygonByPlane(const std::vector<ShadowPoint>& poly,
                        const Eva::EmVector& plane,
                        std::vector<ShadowPoint>* out_poly,
                        std::vector<ShadowPoint>* out_intersections) {
    if (poly.size() < 3 || !out_poly || !out_intersections) return;
    int outside[64];
    for (unsigned int i = 0; i < poly.size(); ++i) {
        Eva::EmVector p;
        p.Set(poly[i].x, poly[i].y, poly[i].z, 1.0f);
        float d = dot3(p, plane);
        outside[i] = (d > plane.w) ? 1 : 0;
    }
    for (unsigned int i = 0; i < poly.size(); ++i) {
        int next = (i + 1) % poly.size();
        if (outside[i] && outside[next]) continue;
        Eva::EmVector p0, p1;
        p0.Set(poly[i].x, poly[i].y, poly[i].z, 1.0f);
        p1.Set(poly[next].x, poly[next].y, poly[next].z, 1.0f);
        if (outside[i]) {
            Eva::EmVector dir = p1 - p0;
            float denom = dot3(dir, plane);
            if (denom != 0.0f) {
                float t = (plane.w - dot3(p0, plane)) / denom;
                if (t >= 0.0f && t <= 1.0f) {
                    ShadowPoint hit = toPoint(p0 + dir * EmVector(t, t, t, t));
                    out_poly->push_back(hit);
                    out_intersections->push_back(hit);
                }
            }
            out_poly->push_back(poly[next]);
        } else if (outside[next]) {
            Eva::EmVector dir = p1 - p0;
            float denom = dot3(dir, plane);
            if (denom != 0.0f) {
                float t = (plane.w - dot3(p0, plane)) / denom;
                if (t >= 0.0f && t <= 1.0f) {
                    ShadowPoint hit = toPoint(p0 + dir * EmVector(t, t, t, t));
                    out_poly->push_back(hit);
                    out_intersections->push_back(hit);
                }
            }
        } else {
            out_poly->push_back(poly[next]);
        }
    }
}

void clipBodyByPlane(std::vector<std::vector<ShadowPoint> > polys,
                     const Eva::EmVector& plane,
                     std::vector<std::vector<ShadowPoint> >* out_polys) {
    if (polys.size() == 0 || !out_polys) return;
    std::vector<std::vector<ShadowPoint> > edges;
    std::vector<std::vector<ShadowPoint> > copy;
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
        if ((*out_polys)[idx].size() == 0) {
            out_polys->pop_back();
            edges.pop_back();
        }
    }
    buildCapPolygon(*out_polys, edges);
    // Release the memory of all three bodies, the by-value argument included.
    for (unsigned int i = 0; i < edges.size(); ++i) {
        std::vector<ShadowPoint> empty;
        edges[i].clear();
        edges[i].swap(empty);
    }
    {
        std::vector<std::vector<ShadowPoint> > empty;
        edges.clear();
        edges.swap(empty);
    }
    for (unsigned int i = 0; i < copy.size(); ++i) {
        std::vector<ShadowPoint> empty;
        copy[i].clear();
        copy[i].swap(empty);
    }
    {
        std::vector<std::vector<ShadowPoint> > empty;
        copy.clear();
        copy.swap(empty);
    }
    for (unsigned int i = 0; i < polys.size(); ++i) {
        std::vector<ShadowPoint> empty;
        polys[i].clear();
        polys[i].swap(empty);
    }
    {
        std::vector<std::vector<ShadowPoint> > empty;
        polys.clear();
        polys.swap(empty);
    }
}

// Swaps two point lists through a copy. Every w becomes 1.
void swapPoints(std::vector<ShadowPoint>* a, std::vector<ShadowPoint>* b) {
    if (!a || !b || a == b) return;
    std::vector<ShadowPoint> tmp;
    tmp.resize(a->size());
    for (unsigned int i = 0; i < a->size(); ++i) {
        tmp[i].Set((*a)[i].x, (*a)[i].y, (*a)[i].z, 1.0f);
    }
    a->resize(b->size());
    for (unsigned int i = 0; i < b->size(); ++i) {
        (*a)[i].Set((*b)[i].x, (*b)[i].y, (*b)[i].z, 1.0f);
    }
    b->resize(tmp.size());
    for (unsigned int i = 0; i < tmp.size(); ++i) {
        (*b)[i].Set(tmp[i].x, tmp[i].y, tmp[i].z, 1.0f);
    }
    std::vector<ShadowPoint> empty;
    tmp.swap(empty);
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
