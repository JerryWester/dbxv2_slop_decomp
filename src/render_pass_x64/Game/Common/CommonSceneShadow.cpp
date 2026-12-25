// XG::Game::Common::CommonSceneShadow
#include "Game/Common/CommonSceneShadow.h"
#include "Eva/EmCamera.h"
#include "Game/Common/MatrixUtil.h"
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
    m_sin_gamma = 1.0f;
    m_adjust_near_clip_coeff = 0;
    m_adjust_near_clip_threshold = 0.85f;
    m_adjust_near_clip = 0;
    m_near_z = 0;
    m_far_z = 0;
    m_aabb_floor_height = -9999.0f;
    m_aabb_ceiling_height = 9999.0f;
    m_frustum_center = EmMathConst::vZero;
    m_frustum_radius = 0;
    m_light_center = EmMathConst::vZero;
    for (int i = 0; i < 8; ++i) m_corners[i] = EmMathConst::vZero;
    for (int i = 0; i < 6; ++i) m_planes[i] = EmMathConst::vZero;
}

CommonSceneShadow::~CommonSceneShadow() {
    for (unsigned int i = 0; i < m_polygons.size(); ++i) std::vector<ShadowPoint>().swap(m_polygons[i]);
    std::vector<std::vector<ShadowPoint> >().swap(m_polygons);
    std::vector<ShadowPoint>().swap(m_points);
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
    EmVector d = at - eye;
    EmVector z;
    z.v = d.v;
    float zlen = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    if (zlen != 0.0f) z.v = _mm_mul_ps(d.v, _mm_set1_ps(1.0f / zlen));
    EmVector x(up.y * z.z - up.z * z.y,
               up.z * z.x - up.x * z.z,
               up.x * z.y - up.y * z.x,
               up.w);
    float xlen = sqrtf(x.x * x.x + x.y * x.y + x.z * x.z);
    if (xlen != 0.0f) x.v = _mm_mul_ps(x.v, _mm_set1_ps(1.0f / xlen));
    EmVector y(z.y * x.z - x.y * z.z,
               x.x * z.z - z.x * x.z,
               z.x * x.y - x.x * z.y,
               z.w);
    out.Row(0).Set(x.x, y.x, z.x, 0.0f);
    out.Row(1).Set(x.y, y.y, z.y, 0.0f);
    out.Row(2).Set(x.z, y.z, z.z, 0.0f);
    out.Row(3).Set(-(x.x * eye.x + x.y * eye.y + x.z * eye.z),
                   -(y.x * eye.x + y.y * eye.y + y.z * eye.z),
                   -(z.x * eye.x + z.y * eye.y + z.z * eye.z),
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

namespace {

inline float vectorLength(EmVector v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }

inline void normalize(EmVector& v) {
    float length = vectorLength(v);
    if (length != 0.0f) v.v = _mm_mul_ps(_mm_set1_ps(1.0f / length), v.v);
}

// The product of the first three parts; w comes from a.
inline EmVector cross(const EmVector& a, const EmVector& b) {
    return EmVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
}

inline EmVector transformPosition(const EmVector& p, const Eva::EmMatrix& m) {
    EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(p.y), m.r[1]), _mm_mul_ps(_mm_set1_ps(p.x), m.r[0])),
                                _mm_mul_ps(_mm_set1_ps(p.z), m.r[2])),
                     m.r[3]);
    return r;
}

inline EmVector transformVector4(const EmVector& p, const Eva::EmMatrix& m) {
    return EmVector(p.x * m.m[0][0] + p.y * m.m[1][0] + p.z * m.m[2][0] + p.w * m.m[3][0],
                    p.x * m.m[0][1] + p.y * m.m[1][1] + p.z * m.m[2][1] + p.w * m.m[3][1],
                    p.x * m.m[0][2] + p.y * m.m[1][2] + p.z * m.m[2][2] + p.w * m.m[3][2],
                    p.x * m.m[0][3] + p.y * m.m[1][3] + p.z * m.m[2][3] + p.w * m.m[3][3]);
}

inline Eva::EmMatrix multiply(const Eva::EmMatrix& a, const Eva::EmMatrix& b) {
    Eva::EmMatrix r = a;
    return mulMatrix(r, b);
}

// Inverts a matrix that only turns and moves.
inline void invertRigid(Eva::EmMatrix& m) {
    EmVector x = m.Row(0), y = m.Row(1), z = m.Row(2), t = m.Row(3);
    m.m[0][0] = x.x;
    m.m[0][1] = y.x;
    m.m[0][2] = z.x;
    m.m[1][0] = x.y;
    m.m[1][1] = y.y;
    m.m[1][2] = z.y;
    m.m[2][0] = x.z;
    m.m[2][1] = y.z;
    m.m[2][2] = z.z;
    m.m[3][0] = -dot3(t, x);
    m.m[3][1] = -dot3(t, y);
    m.m[3][2] = -dot3(t, z);
}

// The plane through p with the normal a x b.
inline EmVector makePlane(const EmVector& p, const EmVector& a, const EmVector& b) {
    EmVector n = cross(a, b);
    normalize(n);
    return EmVector(n.x, n.y, n.z, -n.x * p.x - n.y * p.y - n.z * p.z);
}

inline void setPoint(ShadowPoint& out, const EmVector& v) {
    out.x = v.x;
    out.y = v.y;
    out.z = v.z;
    out.w = v.w;
}

// The corners of the four side faces of the camera frustum.
const int s_frustum_faces[4][4] = {
    { 0, 2, 6, 4 },
    { 1, 3, 7, 5 },
    { 0, 1, 5, 4 },
    { 2, 3, 7, 6 },
};

}  // namespace

// Cuts the visible part of the camera frustum with the box of the scene, adds
// the places where the light enters that box, and fits the light's view and
// projection to the result.
void CommonSceneShadow::calcBegin(const Eva::EmCamera* camera, const EmVector& light_dir) {
    if (!isAvailable()) return;
    m_adjust_near_clip = 1.0f;
    m_light_dir = light_dir;
    normalize(m_light_dir);
    m_shadow_far = m_shadow_far_param;
    m_camera_position = camera->GetPosition();
    m_camera_dir = camera->GetInterest() - camera->GetPosition();
    normalize(m_camera_dir);

    m_polygons.reserve(6);
    m_polygons.resize(6);
    for (unsigned int i = 0; i < m_polygons.size(); ++i) m_polygons[i].resize(4);

    EmVector box_min = m_scene_aabb_min;
    EmVector box_max = m_scene_aabb_max;
    float floor_height = m_aabb_floor_height;
    float ceiling_height = m_aabb_ceiling_height;
    if (m_lispsm && m_moving_aabb) {
        // A box around the camera that holds its whole view.
        const EmVector& position = camera->GetPosition();
        const Eva::EmFrustum& frustum = camera->GetFrustum();
        float scale = m_shadow_far_param / frustum.near_clip;
        EmVector corner(scale * frustum.width * 0.5f, scale * frustum.height * 0.5f, m_shadow_far_param, 1.0f);
        float radius = vectorLength(corner);
        floor_height = position.y + m_aabb_floor_height;
        ceiling_height = position.y + m_aabb_ceiling_height;
        box_min.Set(position.x - radius, floor_height, position.z - radius, 0.0f);
        box_max.Set(position.x + radius, ceiling_height, position.z + radius, 0.0f);
    }
    if (m_force_scene_min_y && m_scene_min_y > box_min.y) box_min.y = m_scene_min_y;
    if (box_min.y <= floor_height) box_min.y = floor_height;
    if (box_max.y >= ceiling_height) box_max.y = ceiling_height;
    float planes[6][4] = {
        { 0.0f, -1.0f, 0.0f, -box_min.y },
        { 0.0f, 1.0f, 0.0f, box_max.y },
        { -1.0f, 0.0f, 0.0f, -box_min.x },
        { 1.0f, 0.0f, 0.0f, box_max.x },
        { 0.0f, 0.0f, -1.0f, -box_min.z },
        { 0.0f, 0.0f, 1.0f, box_max.z },
    };

    // The steeper the camera looks along the light, and the higher it is, the
    // farther the shadows reach.
    Eva::EmFrustum frustum = camera->GetFrustum();
    float cosine = dot3(m_camera_dir, m_light_dir);
    if (cosine < 0.0f) cosine = -cosine;
    float fade = powf(1.0f - cosine, m_shadow_fade);
    float height = (std::max)(m_camera_position.y - m_shadow_height, 0.0f) / (m_shadow_height_offset + 0.01f);
    if (height < 0.0f) {
        height = 0.0f;
    } else if (height > 1.0f) {
        height = 1.0f;
    }
    m_sin_gamma = (1.0f - fade) * height + fade;
    float far_param = m_shadow_far_param;
    float near_param = m_shadow_near;
    float range = (far_param - near_param) * m_sin_gamma + near_param - frustum.near_clip;
    m_shadow_far = range + frustum.near_clip;

    float slope = tanf(frustum.fov_y * 0.5f);
    float near_x = slope * frustum.aspect;
    float distance = near_param;
    if (m_shadow_far >= near_param) distance = (std::min)(m_shadow_far, far_param);
    float far_y = distance * slope;
    float far_x = far_y * frustum.aspect;
    EmVector corners[8];
    corners[0].Set(-near_x, -slope, 1.0f, 1.0f);
    corners[1].Set(near_x, -slope, 1.0f, 1.0f);
    corners[2].Set(-near_x, slope, 1.0f, 1.0f);
    corners[3].Set(near_x, slope, 1.0f, 1.0f);
    corners[4].Set(-far_x, -far_y, distance, 1.0f);
    corners[5].Set(far_x, -far_y, distance, 1.0f);
    corners[6].Set(-far_x, far_y, distance, 1.0f);
    corners[7].Set(far_x, far_y, distance, 1.0f);
    m_near_z = corners[0].z;
    m_far_z = corners[7].z;

    // The inverse of the view, which only turns and moves.
    Eva::EmMatrix inverse = camera->GetViewMatrix();
    invertRigid(inverse);
    for (int i = 0; i < 8; ++i) corners[i] = transformVector4(corners[i], inverse);

    for (int i = 0; i < 4; ++i) {
        setPoint(m_polygons[0][i], corners[i]);
        setPoint(m_polygons[1][i], corners[4 + i]);
        setPoint(m_polygons[2][i], corners[s_frustum_faces[0][i]]);
        setPoint(m_polygons[3][i], corners[s_frustum_faces[1][i]]);
        setPoint(m_polygons[4][i], corners[s_frustum_faces[2][i]]);
        setPoint(m_polygons[5][i], corners[s_frustum_faces[3][i]]);
    }
    if (!m_moving_aabb) {
        for (int i = 0; i < 6; ++i) {
            EmVector plane;
            plane.v = _mm_loadu_ps(planes[i]);
            clipBodyByPlane(m_polygons, plane, &m_polygons);
        }
    }
    if (m_polygons.size() != 0) extrudePolygonsToAABB(m_points, m_polygons, m_light_dir, box_min, box_max);
    m_bounds_min.Set(100000.0f, 100000.0f, 100000.0f, 1.0f);
    m_bounds_max.Set(-100000.0f, -100000.0f, -100000.0f, 1.0f);
    for (unsigned int i = 0; i < m_points.size(); ++i) {
        EmVector p(m_points[i].x, m_points[i].y, m_points[i].z, m_points[i].w);
        m_bounds_min.x = (std::min)(m_bounds_min.x, p.x);
        m_bounds_min.y = (std::min)(m_bounds_min.y, p.y);
        m_bounds_min.z = (std::min)(m_bounds_min.z, p.z);
        m_bounds_max.x = (std::max)(m_bounds_max.x, p.x);
        m_bounds_max.y = (std::max)(m_bounds_max.y, p.y);
        m_bounds_max.z = (std::max)(m_bounds_max.z, p.z);
    }
    for (unsigned int i = 0; i < m_polygons.size(); ++i) std::vector<ShadowPoint>().swap(m_polygons[i]);
    std::vector<std::vector<ShadowPoint> >().swap(m_polygons);

    if (!isAvailable()) return;
    EmVector up = m_camera_dir;
    if (m_perspective) {
        float gamma = dot3(up, m_light_dir);
        m_sin_gamma = gamma;
        if (gamma > 0.9f) {
            // Too close to the light: turn away from it a little.
            const EmVector& axis = fabsf(m_light_dir.y) > 0.9f ? EmMathConst::vX : EmMathConst::vY;
            up.v = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(0.01f), axis.v), up.v);
            normalize(up);
            gamma = dot3(up, m_light_dir);
        }
        if (gamma > m_adjust_near_clip_threshold) {
            m_adjust_near_clip += (gamma - m_adjust_near_clip_threshold) * m_adjust_near_clip_coeff /
                                  (1.0f - m_adjust_near_clip_threshold);
        }
        m_sin_gamma = sqrtf(1.0f - gamma * gamma);
        m_light_up = cross(cross(m_light_dir, up), m_light_dir);
        normalize(m_light_up);
        up = m_light_up;
    }
    EmVector at = m_camera_position + m_light_dir;
    matrixLookAtLH(m_light_view, m_camera_position, at, up);
    calcAABB(m_points, m_bounds_min, m_bounds_max, &m_light_view, nullptr);
    m_corners[0].Set(m_bounds_min.x, m_bounds_min.y, m_bounds_min.z, 1.0f);
    m_corners[1].Set(m_bounds_max.x, m_bounds_min.y, m_bounds_min.z, 1.0f);
    m_corners[2].Set(m_bounds_max.x, m_bounds_max.y, m_bounds_min.z, 1.0f);
    m_corners[3].Set(m_bounds_min.x, m_bounds_max.y, m_bounds_min.z, 1.0f);
    m_corners[4].Set(m_bounds_min.x, m_bounds_min.y, m_bounds_max.z, 1.0f);
    m_corners[5].Set(m_bounds_max.x, m_bounds_min.y, m_bounds_max.z, 1.0f);
    m_corners[6].Set(m_bounds_max.x, m_bounds_max.y, m_bounds_max.z, 1.0f);
    m_corners[7].Set(m_bounds_min.x, m_bounds_max.y, m_bounds_max.z, 1.0f);
    Eva::EmMatrix to_world;
    to_world.Inverse(m_light_view);
    for (int i = 0; i < 8; ++i) m_corners[i] = transformPosition(m_corners[i], to_world);
    m_planes[0].v = makePlane(m_corners[0], m_corners[3] - m_corners[0], m_corners[4] - m_corners[0]).v;
    m_planes[1].v = makePlane(m_corners[6], m_corners[2] - m_corners[6], m_corners[5] - m_corners[6]).v;
    m_planes[2].v = makePlane(m_corners[0], m_corners[4] - m_corners[0], m_corners[1] - m_corners[0]).v;
    m_planes[3].v = makePlane(m_corners[6], m_corners[7] - m_corners[6], m_corners[2] - m_corners[6]).v;
    m_planes[4].v = makePlane(m_corners[0], m_corners[1] - m_corners[0], m_corners[3] - m_corners[0]).v;
    m_planes[5].v = makePlane(m_corners[6], m_corners[5] - m_corners[6], m_corners[7] - m_corners[6]).v;

    if (m_perspective) {
        // Light space perspective: the best near distance for the angle between
        // the view and the light.
        float depth = fabsf(m_bounds_max.y - m_bounds_min.y);
        float inv_sin = 1.0f / m_sin_gamma;
        float base = inv_sin * m_near_z * m_adjust_near_clip;
        float near_clip = (sqrtf((depth * m_sin_gamma + base) * base) + base) * inv_sin;
        near_clip = (std::max)(near_clip, depth * 0.02f);
        float far_clip = near_clip + depth;
        EmVector position;
        position.v = _mm_sub_ps(m_camera_position.v, _mm_mul_ps(_mm_set1_ps(near_clip - m_near_z), m_light_up.v));
        EmVector target = position + m_light_dir;
        matrixLookAtLH(m_view, position, target, m_light_up);
        Eva::EmMatrix lispsm = EmMathConst::mIdentity;
        lispsm.m[1][1] = far_clip / (far_clip - near_clip);
        lispsm.m[1][3] = 1.0f;
        lispsm.m[3][1] = -(far_clip * near_clip) / (far_clip - near_clip);
        lispsm.m[3][3] = 0.0f;
        Eva::EmMatrix projection = multiply(m_view, lispsm);
        calcAABB(m_points, m_bounds_min, m_bounds_max, &projection, nullptr);
        matrixOrthoOffCenterLH(projection, m_bounds_min.x, m_bounds_max.x, m_bounds_min.y, m_bounds_max.y,
                               m_bounds_min.z, m_bounds_max.z);
        m_projection = multiply(lispsm, projection);
        EmVector world_min, world_max;
        calcAABB(m_points, world_min, world_max, nullptr, nullptr);
        m_light_center = (world_min + world_max) * EmVector(0.5f, 0.5f, 0.5f, 0.5f);
        m_frustum_center = transformPosition(m_light_center, m_view);
        m_frustum_radius = vectorLength(world_max - world_min) * 0.5f;
        freePoints(m_points);
    } else {
        // The points stay until the next call here.
        m_view = m_light_view;
        float scale = m_ortho_proj_scale;
        if (scale > 0.0f) {
            float near_z = m_bounds_min.z;
            float far_z = m_bounds_max.z;
            m_projection.Row(0) = EmMathConst::mIdentity.Row(0);
            m_projection.Row(1) = EmMathConst::mIdentity.Row(1);
            m_projection.Row(2) = EmMathConst::mIdentity.Row(2);
            m_projection.Row(3) = EmMathConst::mIdentity.Row(3);
            m_projection.m[0][0] = 2.0f / scale;
            m_projection.m[1][1] = 2.0f / scale;
            m_projection.m[2][2] = 1.0f / (far_z - near_z);
            m_projection.m[3][2] = -near_z / (far_z - near_z);
        } else {
            matrixOrthoOffCenterLH(m_projection, m_bounds_min.x, m_bounds_max.x, m_bounds_min.y, m_bounds_max.y,
                                   m_bounds_min.z, m_bounds_max.z);
        }
        EmVector center;
        center.v = _mm_mul_ps(_mm_add_ps(m_bounds_max.v, m_bounds_min.v), _mm_set1_ps(0.5f));
        m_frustum_center = transformPosition(center, m_view);
        m_frustum_radius = vectorLength(m_bounds_max - m_bounds_min) * 0.5f;
        m_light_center = (m_bounds_min + m_bounds_max) * EmVector(0.5f, 0.5f, 0.5f, 0.5f);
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
