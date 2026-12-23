#include "XG/HeapManager.h"
#include "XG/Heap.h"
#include "XG/NaviPath.h"

#include <cmath>
#include <cstring>

#include "XG/NaviMath.h"

namespace XG {
namespace Game {
namespace Common {
void InvertRigidMatrix(Eva::EmMatrix* matrix);  // 0x140281790
}
}  // namespace Game

namespace {

inline EmVector Transform(const EmVector& v, const Eva::EmMatrix& m) {
    EmVector r;
    r.v = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.y), m.r[1]), _mm_mul_ps(_mm_set1_ps(v.x), m.r[0])),
                     _mm_mul_ps(_mm_set1_ps(v.z), m.r[2]));
    return r;
}

inline EmVector Divide(const EmVector& v, float s) {
    EmVector r;
    r.v = _mm_div_ps(v.v, _mm_set1_ps(s));
    return r;
}

// The matrix that turns the three axes to x, y and z.
inline Eva::EmMatrix MakeView(const EmVector& right, const EmVector& up, const EmVector& direction) {
    Eva::EmMatrix m;
    m.r[0] = right.v;
    m.r[1] = up.v;
    m.r[2] = direction.v;
    m.r[3] = _mm_loadu_ps(&Eva::EmMathConst::vW.x);
    _MM_TRANSPOSE4_PS(m.r[0], m.r[1], m.r[2], m.r[3]);
    return m;
}

inline float GetSign(int side) {
    switch (side) {
    case 1: return -1.0f;
    case 2: return 1.0f;
    }
    return 0.0f;
}

// Where the line through a point starts to be behind the plane of a polygon.
inline float GetPlaneValue(const NaviPolygon* polygon, const EmVector& point) {
    const float* p = polygon->plane;
    return p[1] * point.y + p[0] * point.x + p[2] * point.z + p[3];
}

// The point of a side that is nearest to the origin; the place on the side
// comes from a flat copy of it.
inline EmVector GetNearest(const EmVector& a, const EmVector& b, const EmVector& start, const EmVector& way) {
    const float rate = -((start.y * way.y + start.x * way.x + start.z * way.z) / LengthSquared(way));
    if (rate < 0.0f) return a;
    if (rate > 1.0f) return b;
    return Add(Scale(Sub(b, a), rate), a);
}

}  // namespace

NaviMeshFile::NaviMeshFile(const Header* file) {
    m_file = nullptr;
    if (file) Load(file);
}

inline void NaviMeshFile::Load(const Header* file) {
    Clear();
    const unsigned int version = file->version;
    if (version < 0x30000) return;
    m_file = file;
    const char* base = reinterpret_cast<const char*>(file);
    const unsigned int* offsets = reinterpret_cast<const unsigned int*>(base + file->table_offset);
    const int num = file->mesh_num;
    for (int i = 0; i < num; ++i) {
        m_meshes.push_back(new (nullptr, -1, nullptr)
                               NaviMesh(reinterpret_cast<const NaviMeshData*>(base + offsets[i]), version));
    }
}

NaviMeshFile::~NaviMeshFile() { Clear(); }

NaviMesh* NaviMeshFile::FindMesh(const char* name) const {
    for (auto end = m_meshes.end(), it = m_meshes.begin(); it != end; ++it) {
        NaviMesh* mesh = *it;
        if (strcmp(mesh->GetName(), name) == 0) return mesh;
    }
    return nullptr;
}

void NaviMesh::CollectPolygons(const char* area, std::vector<const NaviPolygon*>* out) const {
    out->clear();
    const NaviMeshData* mesh = data;
    const NaviArea* entry = mesh->GetAreas();
    const int num = mesh->area_num;
    for (int i = 0; i < num; ++i, ++entry) {
        if (strcmp(entry->GetName(mesh), area) == 0) {
            const short* list = reinterpret_cast<const short*>(reinterpret_cast<const char*>(mesh) + entry->list_offset);
            const int polygon_num = *list++;
            for (int j = 0; j < polygon_num; ++j, ++list) out->push_back(data->GetPolygon(*list));
            return;
        }
    }
}

const NaviPolygon* NaviMesh::FindPolygonOnLine(const NaviPath* path, const EmVector* from, const EmVector* to,
                                               float radius, float tolerance, float offset, float* rate,
                                               EmVector* nearest, int side) const {
    const NaviPolygon* hit = nullptr;
    const NaviPolygon* closest = nullptr;
    const EmVector way = Sub(*to, *from);
    const float length = Length(way);
    float best = radius * radius;
    float hit_distance = length;
    float closest_distance = length;
    const EmVector direction = Divide(way, length);
    EmVector side_axis;
    if (fabsf(direction.y) > 0.8f) {
        side_axis = Cross(direction, Eva::EmMathConst::vX);
    } else {
        side_axis = Cross(direction, Eva::EmMathConst::vY);
    }
    const EmVector up = Cross(direction, side_axis);
    Eva::EmMatrix view = MakeView(Cross(direction, up), up, direction);
    const float sign = GetSign(side);
    const NaviPolygon* polygon = data->GetPolygons();
    const NaviVertex* vertices = data->GetVertices();
    const int num = data->polygon_num;
    for (int i = 0; i < num; ++i, ++polygon) {
        if (!polygon->IsOpen() || !path->IsNodeEnabled(i)) continue;
        int inside = 1;
        const float* plane = polygon->plane;
        const float slope = direction.y * plane[1] + direction.x * plane[0] + direction.z * plane[2];
        if (slope == 0.0f) continue;
        const float distance = -(GetPlaneValue(polygon, *from) / slope);
        if (distance <= 0.0f || distance >= hit_distance) continue;
        EmVector corners[3];
        for (int j = 0; j < 3; ++j) {
            corners[j] = Transform(Sub(ToVector(vertices[polygon->vertices[j]]), *from), view);
        }
        if (Cross(Sub(corners[1], corners[0]), Sub(corners[2], corners[1])).z * sign < 0.0f) continue;
        float turn = 0.0f;
        const EmVector* a = &corners[2];
        for (int j = 0; j < 3; ++j) {
            const EmVector* b = &corners[j];
            const float z = Cross(*a, *b).z;
            if (z * turn < 0.0f) {
                inside = 0;
            } else if (turn == 0.0f) {
                turn = z;
            }
            const EmVector point =
                GetNearest(*a, *b, EmVector(a->x, a->y, 0.0f, 0.0f), EmVector(b->x - a->x, b->y - a->y, 0.0f, 0.0f));
            if (point.z >= 0.0f) {
                const float depth = point.z - offset;
                const float value = point.y * point.y + point.x * point.x + depth * depth;
                if (value <= best) {
                    best = value;
                    *nearest = point;
                    closest_distance = point.z;
                    closest = polygon;
                }
            }
            a = b;
        }
        if (inside) {
            hit_distance = distance;
            hit = polygon;
        }
    }
    if (hit && (radius >= tolerance || fabsf(closest_distance - *rate) >= fabsf(hit_distance - *rate))) {
        *rate = hit_distance / length;
        *nearest = Add(Scale(Sub(*to, *from), *rate), *from);
        return hit;
    }
    *rate = closest_distance / length;
    Game::Common::InvertRigidMatrix(&view);
    *nearest = Transform(*nearest, view);
    *nearest = Add(*nearest, *from);
    return closest;
}

const NaviPolygon* NaviMesh::FindPolygon(const NaviPath* path, const EmVector* from, float length, float radius,
                                         float tolerance, float offset, float* rate, EmVector* nearest) const {
    if (!tree) {
        const EmVector to = Sub(*from, Scale(Eva::EmMathConst::vY, length));
        return FindPolygonOnLine(path, from, &to, radius, tolerance, offset, rate, nearest, 2);
    }
    std::vector<const NaviTreeNode*> leaves;
    CollectLeaves(from, radius, &leaves, tree);
    const NaviPolygon* result = nullptr;
    if (leaves.size() >= 1) {
        const NaviPolygon* hit = nullptr;
        const NaviPolygon* closest = nullptr;
        float hit_distance = length;
        float closest_distance = length;
        float best = radius * radius;
        const EmVector& up = Eva::EmMathConst::vY;
        *nearest = Scale(EmVector(-up.x, -up.y, -up.z, -up.w), length);
        const NaviPolygon* polygons = data->GetPolygons();
        const NaviVertex* vertices = data->GetVertices();
        for (const NaviTreeNode* leaf : leaves) {
            const int num = leaf->leaf.num;
            const unsigned short* indices = leaf->leaf.indices;
            for (int i = 0; i < num; ++i) {
                const int index = indices[i];
                const NaviPolygon* polygon = &polygons[index];
                if (!polygon->IsOpen() || !path->IsNodeEnabled(index)) continue;
                int inside = 1;
                const EmVector plane(polygon->plane[0], polygon->plane[1], polygon->plane[2], polygon->plane[3]);
                const float slope = -plane.y;
                if (slope == 0.0f) continue;
                const float distance = -(GetPlaneValue(polygon, *from) / slope);
                if (distance <= 0.0f || distance >= hit_distance) continue;
                EmVector corners[3];
                for (int j = 0; j < 3; ++j) corners[j] = Sub(ToVector(vertices[polygon->vertices[j]]), *from);
                const EmVector* a = &corners[2];
                for (int j = 0; j < 3; ++j) {
                    const EmVector* b = &corners[j];
                    if (Cross(*a, *b).y < 0.0f) {
                        inside = 0;
                        const NaviPolygon::Edge& edge = polygon->edges[(j + 2) % 3];
                        if (edge.neighbor == 0xffff || edge.neighbor_edge == -1) {
                            const EmVector point = GetNearest(*a, *b, EmVector(a->x, 0.0f, a->z, 0.0f),
                                                              EmVector(b->x - a->x, 0.0f, b->z - a->z, 0.0f));
                            if (point.y <= 0.0f) {
                                const float depth = point.y + offset;
                                const float value = depth * depth + (point.z * point.z + point.x * point.x);
                                if (value <= best) {
                                    best = value;
                                    closest_distance = -point.y;
                                    closest = polygon;
                                    *nearest = point;
                                }
                            }
                        }
                    }
                    a = b;
                }
                if (inside) {
                    hit_distance = distance;
                    hit = polygon;
                }
            }
        }
        if (hit && (fabsf(closest_distance - *rate) + 0.1f >= fabsf(hit_distance - *rate) ||
                    hit->IsNeighbor(this, closest) || best >= tolerance * tolerance * 6.25f)) {
            *rate = hit_distance / length;
            *nearest = Sub(*from, Scale(Eva::EmMathConst::vY, hit_distance));
            result = hit;
        } else {
            *rate = closest_distance / length;
            *nearest = Add(*nearest, *from);
            result = closest;
        }
    }
    return result;
}

void NaviMesh::CollectLeaves(const EmVector* point, float radius, std::vector<const NaviTreeNode*>* out,
                             const NaviTreeNode* node) const {
    while (!(node->flags & NaviTreeNode::kFlag_Leaf)) {
        float distance = node->split.z * point->z;
        distance += node->split.x * point->x;
        distance += node->split.distance;
        if (distance >= -radius) {
            CollectLeaves(point, radius, out,
                          reinterpret_cast<const NaviTreeNode*>(reinterpret_cast<const char*>(data) + node->split.front_offset));
        }
        if (distance > radius) return;
        node = reinterpret_cast<const NaviTreeNode*>(reinterpret_cast<const char*>(data) + node->split.back_offset);
    }
    const NaviTreeNode* leaf = node;
    out->push_back(leaf);
}

int NaviMesh::IsOnMesh(const NaviPath* path, const EmVector* from, const EmVector* to, int side) const {
    const EmVector way = Sub(*to, *from);
    const float length = Length(way);
    const EmVector direction = Divide(way, length);
    EmVector side_axis;
    if (fabsf(direction.y) > 0.8f) {
        side_axis = Cross(direction, Eva::EmMathConst::vX);
    } else {
        side_axis = Cross(direction, Eva::EmMathConst::vY);
    }
    const EmVector up = Cross(direction, side_axis);
    Eva::EmMatrix view = MakeView(Cross(direction, up), up, direction);
    const float sign = GetSign(side);
    const NaviPolygon* polygon = data->GetPolygons();
    const NaviVertex* vertices = data->GetVertices();
    const int num = data->polygon_num;
    for (int i = 0; i < num; ++i, ++polygon) {
        if (!polygon->IsOpen() || !path->IsNodeEnabled(i)) continue;
        const float* plane = polygon->plane;
        const float slope = plane[1] * direction.y + plane[0] * direction.x + plane[2] * direction.z;
        if (slope == 0.0f) continue;
        const float distance = -(GetPlaneValue(polygon, *from) / slope);
        if (distance <= 0.0f || distance >= length) continue;
        float turn = sign;
        EmVector a = Transform(Sub(ToVector(vertices[polygon->vertices[2]]), *from), view);
        for (int j = 0;; ++j) {
            if (j >= 3) return 1;
            const EmVector b = Transform(Sub(ToVector(vertices[polygon->vertices[j]]), *from), view);
            const float z = Cross(a, b).z;
            if (z * turn < 0.0f) break;
            if (turn == 0.0f) turn = z;
            a = b;
        }
    }
    return 0;
}

int NaviPolygon::IsNeighbor(const NaviMesh* mesh, const NaviPolygon* other) const {
    const NaviPolygon* polygons = mesh->data->GetPolygons();
    if ((edges[0].neighbor != 0xffff ? &polygons[edges[0].neighbor] : nullptr) == other) return 1;
    if ((edges[1].neighbor != 0xffff ? &polygons[edges[1].neighbor] : nullptr) == other) return 1;
    if ((edges[2].neighbor != 0xffff ? &polygons[edges[2].neighbor] : nullptr) == other) return 1;
    return 0;
}

void NaviMeshFile::Clear() {
    for (auto end = m_meshes.end(), it = m_meshes.begin(); it != end; ++it) {
        if (*it) delete *it;
    }
    m_meshes.clear();
}

}  // namespace XG
