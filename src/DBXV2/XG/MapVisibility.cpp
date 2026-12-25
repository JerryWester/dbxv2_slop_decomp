// What a map can leave out when it is drawn. Boxes that MapEvent adds by name
// hide what lies behind them: once a frame the visible ones are sorted by depth
// and get the planes of their shadow volumes, and models, groups and parts are
// tested against the view and these planes. All names in this file are GUESSES.
#include <math.h>
#include <xmmintrin.h>
#include <list>
#include <vector>

#include "Eva/EmCamera.h"
#include "Eva/EmMath.h"
#include "XG/Heap.h"
#include "XG/MapObject.h"

__declspec(dllimport) void* operator new(size_t size, const char* name, int line, const char* file);
__declspec(dllimport) void* operator new[](size_t size, const char* name, int line, const char* file);
#define MAP_NEW new (nullptr, -1, nullptr)

namespace XG {
using Eva::EmMatrix;
using Eva::EmVector;

namespace Game {
namespace Battle {
EmMatrix* PostMultiplyMatrix(EmMatrix* matrix, const EmMatrix* rhs);  // 0x1400c07d0
}  // namespace Battle
}  // namespace Game

void sub_140096320(EmMatrix* out, const EmMatrix* matrix);  // general inverse

// A box that hides what is behind it.
struct MapOccluder {
    // Not read here. GUESS: a level of detail
    struct Level {
        void* unknown00;
        int unknown08;
        float radius;
    };

    MapOccluder() {
        m_unknown20 = 1;
        m_radius = 0.0f;
        m_depth = 0.0f;
        m_node = nullptr;
        m_local = Eva::EmMathConst::mIdentity;
        m_world = Eva::EmMathConst::mIdentity;
        m_plane_num = 0;
        m_planes[0] = Eva::EmMathConst::mZero;
        m_planes[1] = Eva::EmMathConst::mZero;
        m_planes[2] = Eva::EmMathConst::mZero;
    }

    EmVector& Plane(int index) { return m_planes[index >> 2].Row(index & 3); }

    std::string m_name;
    int m_unknown20;           // +0x20
    EmVector m_half;           // +0x30
    float m_radius;            // +0x40
    float m_depth;             // +0x44, in front of the camera
    MapNode* m_node;           // +0x48
    EmMatrix m_local;          // +0x50
    EmMatrix m_world;          // +0x90
    int m_plane_num;           // +0xd0
    EmMatrix m_planes[3];      // +0xe0, twelve planes; turned so that four are tested at once
    std::vector<Level> m_levels;  // +0x1a0
};

// Another kind of test. Nothing in the program adds one.
class IMapOcclusionTest {
public:
    virtual ~IMapOcclusionTest() {}
    virtual int IsHidden(const EmMatrix& matrix, const EmVector* points, int num, const EmVector* center,
                         float radius) = 0;
};

static int s_plane_num;                               // 0x1415878b0
static Eva::EmFrustum s_frustum;                      // 0x1415878b8
static std::vector<MapOccluder*> s_occluders;         // 0x1415878e0
static std::list<MapOccluder*> s_active;              // 0x1415878f8, the near ones first
static std::vector<IMapOcclusionTest*> s_tests;       // 0x141587908
static EmVector s_position;                           // 0x141587920
static EmVector s_direction;                          // 0x141587930
static EmMatrix s_view;                               // 0x141587940
static EmMatrix s_no_planes;                          // 0x141587980, nothing is behind these
static EmVector s_planes[6];                          // 0x1415879c0, of the view, seen from inside
static float s_far = 1000.0f;                         // 0x1414951f0

// The corners of the six sides of a box: +x, -x, +y, -y, +z, -z.
static const unsigned char s_side_corners[6][4] = {{0, 1, 3, 2}, {4, 5, 7, 6}, {0, 1, 5, 4},
                                                   {2, 3, 7, 6}, {0, 2, 6, 4}, {1, 3, 7, 5}};
// The edge between two sides.
static const unsigned char s_edge_corners[6][6][2] = {
    {{0, 0}, {0, 0}, {0, 1}, {2, 3}, {0, 2}, {1, 3}}, {{0, 0}, {0, 0}, {4, 5}, {6, 7}, {4, 6}, {5, 7}},
    {{0, 1}, {4, 5}, {0, 0}, {0, 0}, {0, 4}, {1, 5}}, {{2, 3}, {6, 7}, {0, 0}, {0, 0}, {2, 6}, {3, 7}},
    {{0, 2}, {4, 6}, {0, 4}, {2, 6}, {0, 0}, {0, 0}}, {{1, 3}, {5, 7}, {1, 5}, {3, 7}, {0, 0}, {0, 0}}};

static inline EmVector Transform(const EmVector& point, const EmMatrix& matrix) {
    EmVector result;
    result.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(point.x), matrix.r[0]),
                                                _mm_mul_ps(_mm_set1_ps(point.y), matrix.r[1])),
                                     _mm_mul_ps(_mm_set1_ps(point.z), matrix.r[2])),
                          matrix.r[3]);
    return result;
}

static inline EmVector Rotate(const EmVector& vector, const EmMatrix& matrix) {
    EmVector result;
    result.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(vector.x), matrix.r[0]),
                                     _mm_mul_ps(_mm_set1_ps(vector.y), matrix.r[1])),
                          _mm_mul_ps(_mm_set1_ps(vector.z), matrix.r[2]));
    return result;
}

static inline float Dot3(const EmVector& a, const EmVector& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

static inline float Distance(const EmVector& plane, const EmVector& point) {
    return Dot3(point, plane) + plane.w;
}

static inline EmVector Add(const EmVector& a, const EmVector& b) {
    EmVector result;
    result.v = _mm_add_ps(a.v, b.v);
    return result;
}

static inline EmVector Sub(const EmVector& a, const EmVector& b) {
    EmVector result;
    result.v = _mm_sub_ps(a.v, b.v);
    return result;
}

static inline EmVector Negate(const EmVector& a) { return EmVector(-a.x, -a.y, -a.z, -a.w); }

static inline EmVector MakePlane(EmVector normal, const EmVector& point) {
    normal.w = -Dot3(normal, point);
    return normal;
}

static inline float Length(const EmVector& a) {
    return sqrtf(Dot3(a, a));
}

static inline void Normalize(EmVector& vector) {
    float length = Length(vector);
    if (length != 0.0f) vector.v = _mm_mul_ps(vector.v, _mm_set1_ps(1.0f / length));
}

static inline float Sum(const EmVector& a) { return a.y + a.x + a.z + a.w; }

// Whether all points lie on the outer side of one plane of the view.
int IsOutsideView(const EmVector* points, int num) {
    for (int i = 0; i < s_plane_num; ++i) {
        const EmVector* point = points;
        for (int k = 0;; ++k, ++point) {
            if (k >= num) return 1;
            if (Distance(s_planes[i], *point) < 0.0f) break;
        }
    }
    return 0;
}

// The two buffers that clipping goes back and forth between.
struct MapClipBuffers {
    explicit MapClipBuffers(int num) {
        m_points[0] = MAP_NEW EmVector[num];
        m_points[1] = MAP_NEW EmVector[num];
    }
    ~MapClipBuffers() {
        delete[] m_points[0];
        delete[] m_points[1];
    }

    EmVector* m_points[2];
};

static inline EmVector Intersect(const EmVector& from, const EmVector& to, float from_distance, float distance) {
    EmVector result;
    result.v = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(fabsf(from_distance / (from_distance - distance))),
                                     _mm_sub_ps(to.v, from.v)),
                          from.v);
    return result;
}

// Whether nothing of a side of a box is in the view, which reaches as far as `distance`.
int IsSideOutsideView(const EmVector* corners, const unsigned char* index, int num, float distance) {
    EmVector low = Transform(corners[index[0]], s_view);
    EmVector high = low;
    for (int i = 1; i < num; ++i) {
        EmVector point = Transform(corners[index[i]], s_view);
        low.v = _mm_min_ps(low.v, point.v);
        high.v = _mm_max_ps(high.v, point.v);
    }
    if (high.z < s_frustum.near_clip || low.z > distance) return 1;
    MapClipBuffers buffers(num + 6);
    EmVector* in = buffers.m_points[0];
    EmVector* out = buffers.m_points[1];
    for (int i = 0; i < num; ++i) in[i] = Transform(corners[index[i]], s_view);
    EmVector planes[5];
    planes[0] = EmVector(0.0f, 0.0f, 1.0f, -s_frustum.near_clip);
    planes[1] = EmVector(s_frustum.unk10[0], 0.0f, s_frustum.unk10[1], 0.0f);
    planes[2] = EmVector(-s_frustum.unk10[0], 0.0f, s_frustum.unk10[1], 0.0f);
    planes[3] = EmVector(0.0f, s_frustum.unk10[2], s_frustum.unk10[3], 0.0f);
    planes[4] = EmVector(0.0f, -s_frustum.unk10[2], s_frustum.unk10[3], 0.0f);
    int next = 0;
    for (int i = 0; i < 5; ++i) {
        const EmVector* last = &in[num - 1];
        float last_distance = Distance(planes[i], *last);
        int count = 0;
        for (int k = 0; k < num; ++k) {
            float d = Distance(planes[i], in[k]);
            if (d > 0.0f) {
                if (last_distance < 0.0f) out[count++] = Intersect(*last, in[k], last_distance, d);
                out[count++] = in[k];
            } else if (d < 0.0f) {
                if (last_distance > 0.0f) out[count++] = Intersect(*last, in[k], last_distance, d);
            } else {
                out[count++] = in[k];
            }
            last = &in[k];
            last_distance = d;
        }
        if (count < 3) return 1;
        in = out;
        out = buffers.m_points[next];
        next ^= 1;
        num = count;
    }
    return 0;
}

int IsHiddenByTest(const EmMatrix& matrix, const EmVector* points, int num, const EmVector* center, float radius) {
    const auto end = s_tests.end();
    for (auto it = s_tests.begin(); it != end; ++it) {
        if ((*it)->IsHidden(matrix, points, num, center, radius)) return 1;
    }
    return 0;
}

MapOccluder* FindOccluder(const char* name) {
    const auto end = s_occluders.end();
    for (auto it = s_occluders.begin(); it != end; ++it) {
        if ((*it)->m_name == name) return *it;
    }
    return nullptr;
}

// Adds a box. Returns null when there is one of that name.
MapOccluder* sub_14033a940(const char* name, const EmVector& half, const EmMatrix& local) {
    if (FindOccluder(name)) return nullptr;
    if (s_occluders.size() == 0) {
        s_no_planes = Eva::EmMathConst::mZero;
        s_no_planes.m[0][3] = 100000.0f;
        s_no_planes.m[1][3] = 100000.0f;
        s_no_planes.m[2][3] = 100000.0f;
        s_no_planes.m[3][3] = 100000.0f;
    }
    MapOccluder* occluder = MAP_NEW MapOccluder;
    occluder->m_name = name;
    occluder->m_half = half;
    occluder->m_node = nullptr;
    occluder->m_local = local;
    float radius = Length(occluder->m_half);
    occluder->m_radius = radius;
    occluder->m_levels.clear();
    MapOccluder::Level level = {nullptr, 0, radius};
    occluder->m_levels.push_back(level);
    s_occluders.push_back(occluder);
    return occluder;
}

int ArePointsHidden(const EmVector* points, int num, const EmVector& center, float radius, float distance);  // 0x14033b3b0

// Whether a box cannot be seen.
int sub_14033add0(const EmVector& center, const EmVector& half, float radius, float distance) {
    EmVector high = Add(half, center);
    EmVector low = Sub(center, half);
    EmVector corners[8];
    corners[0] = high;
    corners[1].Set(high.x, high.y, low.z, 0.0f);
    corners[2].Set(high.x, low.y, high.z, 0.0f);
    corners[3].Set(high.x, low.y, low.z, 0.0f);
    corners[4].Set(low.x, high.y, high.z, 0.0f);
    corners[5].Set(low.x, high.y, low.z, 0.0f);
    corners[6].Set(low.x, low.y, high.z, 0.0f);
    corners[7] = low;
    return ArePointsHidden(corners, 8, center, radius, distance);
}

// Whether a sphere cannot be seen.
int sub_14033af40(const EmVector& center, float radius, float distance) {
    if (IsHiddenByTest(Eva::EmMathConst::mIdentity, nullptr, 0, &center, radius)) return 1;
    EmVector place = Transform(center, s_view);
    float z = place.z;
    float depth = z - radius;
    if (z + radius < s_frustum.near_clip) return 1;
    if (distance <= 0.0f) distance = s_far;
    if (depth > distance) return 1;
    if (s_frustum.unk10[1] * z + radius < fabsf(s_frustum.unk10[0] * place.x)) return 1;
    if (s_frustum.unk10[3] * z + radius < fabsf(s_frustum.unk10[2] * place.y)) return 1;
    EmVector margin;
    margin.v = _mm_set1_ps(radius);
    for (MapOccluder* occluder : s_active) {
        if (depth < occluder->m_depth) break;
        EmVector a = Transform(center, occluder->m_planes[0]);
        EmVector b = Transform(center, occluder->m_planes[1]);
        EmVector c = Transform(center, occluder->m_planes[2]);
        EmVector low;
        low.v = _mm_min_ps(_mm_sub_ps(_mm_min_ps(_mm_min_ps(a.v, b.v), c.v), margin.v),
                           Eva::EmMathConst::vZero.v);
        if (Sum(low) >= 0.0f) return 1;
    }
    return 0;
}

// Whether a part of a model cannot be seen.
int sub_14033b1b0(const MapModelPart& part, float distance) {
    EmVector center(part.m_middle.x, part.m_middle.y, part.m_middle.z, 0.0f);
    EmVector high(part.m_middle.x + part.m_half.x, part.m_middle.y + part.m_half.y, part.m_middle.z + part.m_half.z, 0.0f);
    EmVector low(part.m_middle.x - part.m_half.x, part.m_middle.y - part.m_half.y, part.m_middle.z - part.m_half.z, 0.0f);
    EmVector corners[8];
    corners[0] = high;
    corners[1].Set(high.x, high.y, low.z, 0.0f);
    corners[2].Set(high.x, low.y, high.z, 0.0f);
    corners[3].Set(high.x, low.y, low.z, 0.0f);
    corners[4].Set(low.x, high.y, high.z, 0.0f);
    corners[5].Set(low.x, high.y, low.z, 0.0f);
    corners[6].Set(low.x, low.y, high.z, 0.0f);
    corners[7] = low;
    return ArePointsHidden(corners, 8, center, part.m_radius, distance);
}

// Whether points around a middle cannot be seen.
int ArePointsHidden(const EmVector* points, int num, const EmVector& center, float radius, float distance) {
    if (IsHiddenByTest(Eva::EmMathConst::mIdentity, points, num, &center, radius)) return 1;
    EmVector place = Transform(center, s_view);
    float z = place.z;
    float depth = z - radius;
    if (z + radius < s_frustum.near_clip) return 1;
    if (distance <= 0.0f) distance = s_far;
    if (depth > distance) return 1;
    if (s_frustum.unk10[1] * z + radius < fabsf(s_frustum.unk10[0] * place.x)) return 1;
    if (s_frustum.unk10[3] * z + radius < fabsf(s_frustum.unk10[2] * place.y)) return 1;
    if (IsOutsideView(points, num)) return 1;
    for (MapOccluder* occluder : s_active) {
        if (depth < occluder->m_depth) break;
        const EmVector* point = points;
        for (int i = 0;; ++i, ++point) {
            if (i >= num) return 1;
            // The smallest distances from the planes, or 0.
            EmVector a = Transform(*point, occluder->m_planes[0]);
            EmVector b = Transform(*point, occluder->m_planes[1]);
            EmVector c = Transform(*point, occluder->m_planes[2]);
            EmVector low;
            low.v = _mm_min_ps(_mm_min_ps(_mm_min_ps(a.v, b.v), c.v), Eva::EmMathConst::vZero.v);
            if (Sum(low) < 0.0f) break;
        }
    }
    return 0;
}

static inline void DeleteOccluder(MapOccluder* occluder) {
    if (!occluder) return;
    for (auto it = s_occluders.begin(); it != s_occluders.end(); ++it) {
        if (*it == occluder) {
            s_occluders.erase(it);
            break;
        }
    }
    for (auto it = s_active.begin(); it != s_active.end(); ++it) {
        if (*it == occluder) {
            s_active.erase(it);
            break;
        }
    }
    delete occluder;
}

// Removes all boxes.
void sub_14033b680() {
    s_active.clear();
    for (int i = static_cast<int>(s_occluders.size()) - 1; i >= 0; --i) DeleteOccluder(s_occluders[i]);
    s_occluders = std::vector<MapOccluder*>();
    s_active = std::list<MapOccluder*>();
}

static inline int IsBehind(const MapOccluder* occluder, const EmVector* points) {
    for (int i = 0;; ++i) {
        if (i >= 8) return 1;
        EmVector a = Transform(points[i], occluder->m_planes[0]);
        EmVector b = Transform(points[i], occluder->m_planes[1]);
        EmVector c = Transform(points[i], occluder->m_planes[2]);
        EmVector low;
        low.v = _mm_min_ps(_mm_min_ps(_mm_min_ps(a.v, b.v), c.v), Eva::EmMathConst::vZero.v);
        if (Sum(low) < 0.0f) return 0;
    }
}

// Takes over the view of a camera and prepares the boxes that are in it. Returns how many there are.
int sub_14033b880(const Eva::EmCamera* camera, float distance) {
    s_active.clear();
    s_plane_num = 0;
    if (!camera) return 0;
    const EmVector& position = camera->GetPosition();
    const Eva::EmFrustum& frustum = camera->GetFrustum();
    const EmMatrix& view = camera->GetViewMatrix();
    if (distance <= 0.0f) distance = frustum.far_clip;
    s_position = position;
    s_direction.v = _mm_sub_ps(camera->GetInterest().v, s_position.v);
    Normalize(s_direction);
    s_view = view;
    s_far = distance;
    s_frustum = frustum;
    EmMatrix inverse;
    sub_140096320(&inverse, &view);

    EmVector normal = Negate(s_direction);
    s_planes[0] = MakePlane(normal, position);
    normal.v = _mm_mul_ps(s_planes[0].v, _mm_set1_ps(-1.0f));
    EmVector end;
    end.v = _mm_add_ps(position.v, _mm_mul_ps(_mm_set1_ps(distance), s_direction.v));
    s_planes[5] = MakePlane(normal, end);
    s_planes[1] = MakePlane(Rotate(EmVector(-frustum.unk10[0], 0.0f, -frustum.unk10[1], 0.0f), inverse), position);
    s_planes[2] = MakePlane(Rotate(EmVector(frustum.unk10[0], 0.0f, -frustum.unk10[1], 0.0f), inverse), position);
    s_planes[3] = MakePlane(Rotate(EmVector(0.0f, -frustum.unk10[2], -frustum.unk10[3], 0.0f), inverse), position);
    s_planes[4] = MakePlane(Rotate(EmVector(0.0f, frustum.unk10[2], -frustum.unk10[3], 0.0f), inverse), position);
    s_plane_num = 6;

    for (MapOccluder* occluder : s_occluders) {
        EmVector center = Transform(occluder->m_local.Row(3), occluder->m_world);
        float radius = occluder->m_radius;
        EmVector place = Transform(center, view);
        float z = place.z;
        occluder->m_depth = z;
        occluder->m_plane_num = 0;
        if (z + radius < frustum.near_clip) continue;
        if (z - radius > distance) continue;
        if (z * frustum.unk10[1] + radius < fabsf(place.x * frustum.unk10[0])) continue;
        if (z * frustum.unk10[3] + radius < fabsf(place.y * frustum.unk10[2])) continue;
        auto it = s_active.begin();
        for (; it != s_active.end(); ++it) {
            if (occluder->m_depth < (*it)->m_depth) break;
        }
        s_active.insert(it, occluder);
    }

    for (auto it = s_active.begin(); it != s_active.end();) {
        MapOccluder* occluder = *it;
        EmMatrix matrix = occluder->m_local;
        matrix = *Game::Battle::PostMultiplyMatrix(&matrix, &occluder->m_world);
        const EmVector center = matrix.Row(3);
        EmVector x, y, z;
        x.v = _mm_mul_ps(matrix.r[0], _mm_set1_ps(occluder->m_half.x));
        y.v = _mm_mul_ps(matrix.r[1], _mm_set1_ps(occluder->m_half.y));
        z.v = _mm_mul_ps(matrix.r[2], _mm_set1_ps(occluder->m_half.z));
        EmVector corners[8];
        corners[0].v = _mm_add_ps(_mm_add_ps(_mm_add_ps(center.v, x.v), y.v), z.v);
        corners[1].v = _mm_sub_ps(_mm_add_ps(_mm_add_ps(center.v, x.v), y.v), z.v);
        corners[2].v = _mm_add_ps(_mm_sub_ps(_mm_add_ps(center.v, x.v), y.v), z.v);
        corners[3].v = _mm_sub_ps(_mm_sub_ps(_mm_add_ps(center.v, x.v), y.v), z.v);
        corners[4].v = _mm_add_ps(_mm_add_ps(_mm_sub_ps(center.v, x.v), y.v), z.v);
        corners[5].v = _mm_sub_ps(_mm_add_ps(_mm_sub_ps(center.v, x.v), y.v), z.v);
        corners[6].v = _mm_add_ps(_mm_sub_ps(_mm_sub_ps(center.v, x.v), y.v), z.v);
        corners[7].v = _mm_sub_ps(_mm_sub_ps(_mm_sub_ps(center.v, x.v), y.v), z.v);

        // Out of the view, or behind a nearer box.
        int hidden = IsOutsideView(corners, 8);
        for (auto nearer = s_active.begin(); !hidden && nearer != it; ++nearer) hidden = IsBehind(*nearer, corners);
        if (hidden) {
            it = s_active.erase(it);
            continue;
        }

        occluder->m_planes[0] = s_no_planes;
        occluder->m_planes[1] = s_no_planes;
        occluder->m_planes[2] = s_no_planes;
        // The sides that face the camera and are in the view take the planes from 6 on.
        unsigned char sides = 0;
        const EmVector normals[6] = {matrix.Row(0),         Negate(matrix.Row(0)), matrix.Row(1),
                                     Negate(matrix.Row(1)), matrix.Row(2),         Negate(matrix.Row(2))};
        const EmVector offsets[6] = {x, Negate(x), y, Negate(y), z, Negate(z)};
        int next = 6;
        for (int i = 0; i < 6; ++i) {
            EmVector point;
            point.v = _mm_add_ps(center.v, offsets[i].v);
            EmVector plane = MakePlane(normals[i], point);
            if (Distance(plane, position) > 0.0f && !IsSideOutsideView(corners, s_side_corners[i], 4, distance)) {
                occluder->Plane(next) = Negate(plane);
                ++next;
                sides |= 1 << i;
            }
        }
        if (!sides) {
            it = s_active.erase(it);
            continue;
        }
        occluder->m_plane_num = next - 6;

        // The outline: edges between a side that faces the camera and one that does not.
        int edges = 0;
        for (int i = 0; i < 6; ++i) {
            if (!(sides & (1 << i))) continue;
            const int first = i & ~1;
            for (int k = (first + 2) % 6; k != first; k = (k + 1) % 6) {
                if (sides & (1 << k)) continue;
                EmVector a = corners[s_edge_corners[i][k][0]];
                EmVector b = corners[s_edge_corners[i][k][1]];
                EmVector from = Transform(a, s_view);
                EmVector to = Transform(b, s_view);
                if ((to.z > from.z ? to.z : from.z) < s_frustum.near_clip) continue;
                if ((to.z < from.z ? to.z : from.z) > distance) continue;
                float from_side = from.x * s_frustum.unk10[0];
                float from_limit = from.z * s_frustum.unk10[1];
                float to_side = to.x * s_frustum.unk10[0];
                float to_limit = to.z * s_frustum.unk10[1];
                if (from_side > from_limit && to_side > to_limit) continue;
                if (from_side < -from_limit && to_side < -to_limit) continue;
                from_side = from.y * s_frustum.unk10[2];
                from_limit = from.z * s_frustum.unk10[3];
                to_side = to.y * s_frustum.unk10[2];
                to_limit = to.z * s_frustum.unk10[3];
                if (from_side > from_limit && to_side > to_limit) continue;
                if (from_side < -from_limit && to_side < -to_limit) continue;
                b.v = _mm_sub_ps(b.v, position.v);
                a.v = _mm_sub_ps(a.v, position.v);
                EmVector plane(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, a.w);
                Normalize(plane);
                plane = MakePlane(plane, position);
                if (Distance(plane, center) < 0.0f) plane.v = _mm_mul_ps(plane.v, _mm_set1_ps(-1.0f));
                occluder->Plane(edges) = plane;
                ++edges;
            }
        }
        occluder->m_plane_num += edges;
        for (int i = 0; i < 3; ++i) {
            __m128* r = occluder->m_planes[i].r;
            _MM_TRANSPOSE4_PS(r[0], r[1], r[2], r[3]);
        }
        ++it;
    }
    return static_cast<int>(s_active.size());
}

}  // namespace XG
