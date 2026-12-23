// SetMesh and the vectors allocate inside a terminate region.
#define XG_HEAP_NEW_NOEXCEPT noexcept
#include "XG/Heap.h"
#include "XG/NaviPath.h"

#include <cmath>

namespace XG {

using Eva::EmVector;

namespace {

inline EmVector ToVector(const NaviVertex& v) { return EmVector(v.x, v.y, v.z, 0.0f); }

inline float LengthSquared(const EmVector& v) { return v.y * v.y + v.x * v.x + v.z * v.z; }
inline float Length(const EmVector& v) { return sqrtf(v.y * v.y + v.x * v.x + v.z * v.z); }

// The middle of a triangle.
inline EmVector GetCenter(const NaviPolygon* polygon, const NaviVertex* vertices) {
    const NaviVertex& a = vertices[polygon->vertices[0]];
    const NaviVertex& b = vertices[polygon->vertices[1]];
    const NaviVertex& c = vertices[polygon->vertices[2]];
    return EmVector((a.x + b.x + c.x) * (1.0f / 3.0f), (a.y + b.y + c.y) * (1.0f / 3.0f),
                    (a.z + b.z + c.z) * (1.0f / 3.0f), 0.0f);
}

// The left operand is copied and then changed in place, like an operator-=.
inline EmVector Add(const EmVector& a, const EmVector& b) {
    EmVector r = a;
    r.v = _mm_add_ps(r.v, b.v);
    return r;
}

inline EmVector Sub(const EmVector& a, const EmVector& b) {
    EmVector r = a;
    r.v = _mm_sub_ps(r.v, b.v);
    return r;
}

inline EmVector Scale(const EmVector& v, float s) {
    EmVector r = v;
    r.v = _mm_mul_ps(r.v, _mm_set1_ps(s));
    return r;
}

inline EmVector Scale(float s, const EmVector& v) {
    EmVector r;
    r.v = _mm_mul_ps(_mm_set1_ps(s), v.v);
    return r;
}

// Side cut by the triangle's other two sides, by the side the path came in through.
// Index into NaviPolygon::edge_distances.
const signed char kEdgeDistanceIndex[3][3] = {{-1, 0, 2}, {0, -1, 1}, {2, 1, -1}};

inline bool operator!=(const EmVector& a, const EmVector& b) {
    return a.x != b.x || a.y != b.y || a.z != b.z || a.w != b.w;
}

// On which side of the line from origin to b a point lies, seen from above.
inline float GetSideOf(const EmVector& origin, const EmVector& a, const EmVector& b) {
    return (b.z - origin.z) * (a.x - origin.x) - (b.x - origin.x) * (a.z - origin.z);
}

inline EmVector Cross(const EmVector& a, const EmVector& b) {
    return EmVector(b.z * a.y - b.y * a.z, b.x * a.z - b.z * a.x, b.y * a.x - b.x * a.y, a.w);
}

inline float Dot(const EmVector& a, const EmVector& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

// The link behind a side number above the three real sides.
inline const NaviLink* GetLink(const NaviMeshData* data, const NaviLinkList* list, int index) {
    if (list->num > index) {
        return reinterpret_cast<const NaviLink*>(reinterpret_cast<const char*>(data) + data->link_offset) +
               list->indices[list->first + index];
    }
    return nullptr;
}

inline const NaviLinkList* GetLinkList(const NaviMeshData* data, const NaviPolygon* polygon) {
    return polygon->link_offset
               ? reinterpret_cast<const NaviLinkList*>(reinterpret_cast<const char*>(data) + polygon->link_offset)
               : nullptr;
}

}  // namespace

// 0x14034ede0: the way between the sides two neighbors on the path are entered by.
float GetEdgeDistance(const NaviPolygon* a, int a_edge, const NaviPolygon* b, int b_edge, const NaviVertex* vertices,
                      const NaviMesh* mesh) {
    EmVector to;
    if (b_edge < 3) {
        EmVector first = ToVector(vertices[b->vertices[b_edge]]);
        EmVector second = ToVector(vertices[b->vertices[(b_edge + 1) % 3]]);
        to = Scale(0.5f, Add(first, second));
    } else {
        const NaviLinkList* list = GetLinkList(mesh->data, b);
        if (list) {
            const NaviLink* link = GetLink(mesh->data, list, b_edge - 3);
            if (link) {
                to = ToVector(vertices[link->vertex]);
            } else {
                to = GetCenter(b, vertices);
            }
        } else {
            to = GetCenter(b, vertices);
        }
    }
    EmVector from;
    if (a_edge < 3) {
        EmVector first = ToVector(vertices[a->vertices[a_edge]]);
        EmVector second = ToVector(vertices[a->vertices[(a_edge + 1) % 3]]);
        from = Scale(0.5f, Add(first, second));
    } else {
        const NaviLinkList* list = GetLinkList(mesh->data, a);
        if (list) {
            const NaviLink* link = GetLink(mesh->data, list, a_edge - 3);
            if (link) {
                from = ToVector(vertices[link->vertex]);
            } else {
                from = GetCenter(b, vertices);
            }
        } else {
            from = GetCenter(b, vertices);
        }
    }
    return Length(Sub(to, from));
}

NaviPath::NaviPath() {
    m_mesh = nullptr;
    m_flags = kFlag_NeedSearch | kFlag_NeedPoints;
    m_radius = 0.0f;
    m_height = 1.0f;
    m_height_up = 0.5f;
    m_height_down = -10.0f;
    m_start = Eva::EmMathConst::vZero;
    m_goal = Eva::EmMathConst::vZero;
    m_start_on_mesh = Eva::EmMathConst::vZero;
    m_goal_on_mesh = Eva::EmMathConst::vZero;
    m_start_polygon = nullptr;
    m_goal_polygon = nullptr;
    m_cost = -1.0f;
    m_point_num = 0;
    m_point_index = -1;
    m_points = nullptr;
    m_interval = 30;
    m_wait = 0;
}

inline NaviPath::~NaviPath() {
    if (m_points) {
        delete[] m_points;
    }
}

void NaviPath::SetMesh(const NaviMesh* mesh) {
    if (m_mesh != mesh) {
        const NaviMeshData* data = mesh->data;
        int num = data->polygon_num;
        const NaviPolygon* polygon = data->GetPolygons();
        const Node empty = Node();
        m_mesh = mesh;
        m_nodes.clear();
        m_nodes.resize(num, empty);
        for (int i = 0; i < num; ++i, ++polygon) {
            m_nodes[i].polygon = polygon;
        }
        m_flags |= kFlag_NeedSearch | kFlag_NeedPoints;
        if (m_points) {
            delete[] m_points;
        }
        // Not new EmVector[]: the original has no cleanup for a failing constructor.
        m_points = reinterpret_cast<EmVector*>(new (nullptr, -1, nullptr) __m128[num]);
        m_point_num = 0;
        m_point_index = -1;
    }
}

void NaviPath::SetRadius(float radius) {
    if (m_radius != radius) {
        m_radius = radius;
    }
}

void NaviPath::SetHeightRange(float up, float down) {
    m_height_up = up;
    m_height_down = down;
}

void NaviPath::SetHeight(float height) {
    if (m_height != height) {
        m_height = height;
    }
}

float NaviPath::GetHeight() const {
    return m_height;
}

void NaviPath::SetStart(const EmVector& position) {
    if (position != m_start) {
        m_start = position;
        m_flags |= kFlag_StartChanged;
    }
}

void NaviPath::SetGoal(const EmVector& position) {
    if (position != m_goal) {
        m_goal = position;
        m_flags |= kFlag_GoalChanged;
    }
}

const EmVector& NaviPath::GetGoal() const {
    return m_goal;
}

int NaviPath::IsStartOnMesh() const {
    if (m_flags & kFlag_StartChanged) {
        EmVector from = m_start;
        from.y += m_height_up;
        EmVector to = m_start;
        to.y += m_height_down;
        return m_mesh->IsOnMesh(this, &from, &to, 2);
    }
    return m_flags & kFlag_StartOnMesh;
}

int NaviPath::IsGoalOnMesh() const {
    if (m_flags & kFlag_GoalChanged) {
        EmVector from = m_goal;
        from.y += m_height_up;
        EmVector to = m_goal;
        to.y += m_height_down;
        return m_mesh->IsOnMesh(this, &from, &to, 2);
    }
    return m_flags & kFlag_GoalOnMesh;
}

void NaviPath::SetNarrowGoal(int enable) {
    if (enable) {
        m_flags |= kFlag_NarrowGoal;
    } else {
        m_flags &= ~kFlag_NarrowGoal;
    }
}

int NaviPath::IsNarrowGoal() const {
    return m_flags & kFlag_NarrowGoal;
}

void NaviPath::SetKeepPosition(int enable) {
    if (enable) {
        m_flags |= kFlag_KeepPosition;
    } else {
        m_flags &= ~kFlag_KeepPosition;
    }
}

int NaviPath::IsKeepPosition() const {
    return m_flags & kFlag_KeepPosition;
}

void NaviPath::SetStopOnMesh(int enable) {
    if (enable) {
        m_flags |= kFlag_StopOnMesh;
    } else {
        m_flags &= ~kFlag_StopOnMesh;
    }
}

int NaviPath::IsStopOnMesh() const {
    return m_flags & kFlag_StopOnMesh;
}

void NaviPath::Invalidate() {
    m_flags |= kFlag_StartChanged | kFlag_GoalChanged | kFlag_NeedSearch | kFlag_NeedPoints;
    m_wait = 0;
}

int NaviPath::Search(int nearest) {
    const NaviPolygon* old_start = m_start_polygon;
    const NaviPolygon* old_goal = m_goal_polygon;
    EmVector start = m_start_on_mesh;
    EmVector goal = m_goal_on_mesh;
    if (m_wait > 0) {
        --m_wait;
        return (m_flags >> 15) & 1;
    }
    m_wait = 0;
    if (m_flags & kFlag_StartChanged) {
        EmVector from = m_start;
        from.y += m_height_up;
        EmVector to = m_start;
        to.y += m_height_down;
        float rate = fabsf(m_height_up / (m_height_up - m_height_down));
        EmVector point;
        m_start_polygon = m_mesh->FindPolygon(this, &from, &to, m_height, m_radius, -m_height_up, &rate, &point);
        m_flags &= ~kFlag_StartOnMesh;
        if (m_start_polygon) {
            EmVector on_mesh = Add(from, Scale(Sub(to, from), rate));
            if (LengthSquared(Sub(on_mesh, point)) > m_radius * m_radius) {
                m_flags |= kFlag_StartOffMesh;
                m_start_on_mesh = point;
            } else {
                m_flags |= kFlag_StartOnMesh;
                m_start_on_mesh = on_mesh;
            }
        }
        if (m_start_polygon != old_start) {
            m_flags |= kFlag_NeedSearch;
        }
    }
    if (m_flags & kFlag_GoalChanged) {
        float height = (m_flags & kFlag_NarrowGoal) ? m_radius * 2.0f : m_height;
        EmVector from = m_goal;
        from.y += m_height_up;
        EmVector to = m_goal;
        to.y += m_height_down;
        float rate = fabsf(m_height_up / (m_height_up - m_height_down));
        EmVector point;
        m_goal_polygon = m_mesh->FindPolygon(this, &from, &to, height, m_radius, -m_height_up, &rate, &point);
        m_flags &= ~kFlag_GoalOnMesh;
        if (m_goal_polygon) {
            EmVector on_mesh = Add(from, Scale(Sub(to, from), rate));
            if (LengthSquared(Sub(on_mesh, point)) > m_radius * m_radius) {
                m_goal_on_mesh = point;
                m_flags |= kFlag_GoalOffMesh;
            } else {
                m_goal_on_mesh = on_mesh;
                m_flags |= kFlag_GoalOnMesh;
            }
            if (m_goal_polygon != old_goal || m_point_index >= m_point_num - 2) {
                m_flags |= kFlag_NeedSearch;
            }
        } else if (old_goal) {
            m_flags |= kFlag_NeedSearch;
        }
    }
    m_flags &= ~(kFlag_StartChanged | kFlag_GoalChanged);
    // The original multiplies the two addresses to test both at once.
    if (reinterpret_cast<size_t>(m_start_polygon) * reinterpret_cast<size_t>(m_goal_polygon) == 0) {
        m_flags &= ~(kFlag_Found | kFlag_NeedSearch);
        m_flags |= kFlag_NeedPoints;
        m_steps.clear();
        m_wait = m_interval;
        return 0;
    }

    const NaviMeshData* data = m_mesh->data;
    const NaviPolygon* polygons = data->GetPolygons();
    const NaviVertex* vertices = data->GetVertices();
    Node* goal_node = GetNode(m_goal_polygon);
    if (m_flags & kFlag_NeedSearch) {
        m_wait = m_interval;
        m_point_index = 0;
        m_steps.clear();
        Step step;
        if (m_start_polygon == m_goal_polygon) {
            step.polygon = m_start_polygon;
            step.edge = -1;
            m_steps.push_back(step);
            m_cost = 0.0f;
            m_flags &= ~kFlag_NeedSearch;
            m_flags |= kFlag_Found | kFlag_NeedPoints;
            return 1;
        }
        ResetNodes();
        Node* list = nullptr;
        Node* start_node = GetNode(m_start_polygon);
        Node* best = GetNode(m_start_polygon);
        float best_distance = LengthSquared(Sub(m_goal_on_mesh, m_start_on_mesh));
        SetNode(start_node, nullptr, -1, -1, 0.0f, 0.0f);
        start_node->flags = Node::kFlag_Done;
        const NaviVertex* a = &vertices[m_start_polygon->vertices[0]];
        for (int i = 0; i < 3; ++i) {
            const NaviPolygon::Edge& edge = m_start_polygon->edges[i];
            const NaviVertex* b = &vertices[m_start_polygon->vertices[(i + 1) % 3]];
            if (edge.neighbor != 0xffff && (~edge.flags & NaviPolygon::kFlag_Closed)) {
                const NaviPolygon* neighbor = &polygons[edge.neighbor];
                if (neighbor->IsOpen()) {
                    Node* node = GetNode(neighbor);
                    if (!(node->flags & Node::kFlag_Disabled)) {
                        EmVector pa = ToVector(*a);
                        EmVector middle = Add(pa, Scale(Sub(ToVector(*b), pa), 0.5f));
                        float cost = Length(Sub(start, middle));
                        OpenNode(&list, node, start_node, i, edge.neighbor_edge, cost, Length(Sub(goal, middle)) + cost);
                    }
                }
            }
            a = b;
        }
        while (list) {
            Node* node = list;
            list = node->next;
            node->flags |= Node::kFlag_Done;
            const NaviPolygon* polygon = node->polygon;
            int from_edge = node->edge;
            for (int i = 0; i < 3; ++i) {
                const NaviPolygon::Edge& edge = polygon->edges[i];
                if (i == from_edge || (edge.flags & NaviPolygon::kFlag_Closed)) {
                    continue;
                }
                const NaviPolygon* neighbor = edge.neighbor != 0xffff ? &polygons[edge.neighbor] : nullptr;
                Node* next = GetNode(neighbor);
                if (!neighbor->IsOpen() || (next->flags & Node::kFlag_Disabled)) {
                    next->flags |= Node::kFlag_Done;
                    continue;
                }
                float cost = polygon->cost + node->cost + edge.cost + node->weight;
                if (from_edge != -1) {
                    cost += i < 3 && from_edge < 3 ? polygon->edge_distances[kEdgeDistanceIndex[i][from_edge]] : 0.0f;
                } else {
                    cost += GetEdgeDistance(polygon, i, node->parent->polygon, node->parent_edge, vertices, m_mesh);
                }
                float distance = LengthSquared(Sub(m_goal_on_mesh, GetCenter(neighbor, vertices)));
                float total = sqrtf(distance) + cost;
                if (distance < best_distance) {
                    best = next;
                    best_distance = distance;
                }
                if (total >= goal_node->cost) {
                    next->flags |= Node::kFlag_Done;
                } else {
                    OpenNode(&list, next, node, i, edge.neighbor_edge, cost, total);
                }
            }
        }
        if (goal_node->parent) {
            m_cost = goal_node->cost;
            AddStep(goal_node, &step, -1);
            if (!m_steps.empty()) {
                m_steps.back().edge = -1;
            }
            m_flags |= kFlag_Found;
        } else {
            if (nearest) {
                m_cost = best->cost;
                AddStep(best, &step, -1);
                if (!m_steps.empty()) {
                    m_steps.back().edge = -1;
                }
            } else {
                m_cost = -1.0f;
            }
            m_flags &= ~kFlag_Found;
        }
        m_flags &= ~kFlag_NeedSearch;
        m_flags |= kFlag_NeedPoints;
    }
    return (m_flags >> 15) & 1;
}

void NaviPath::AddPoint(const EmVector& point) {
    int num = m_point_num;
    if (num == 0 || m_points[num - 1] != point) {
        m_points[num] = point;
        ++m_point_num;
    }
}

void NaviPath::MakePoints() {
    if (m_flags & kFlag_NeedPoints) {
        m_flags &= ~(kFlag_NeedPoints | kFlag_Unknown4000);
        const NaviVertex* vertices = m_mesh->data->GetVertices();
        m_point_num = 0;
        if (m_steps.size() > 1) {
            for (int i = 0; i < static_cast<int>(m_steps.size()); ++i) {
                const NaviPolygon* polygon = m_steps[i].polygon;
                int edge = GetNode(polygon)->edge;
                EmVector point;
                if (edge >= 0 && edge < 3) {
                    const NaviVertex& b = vertices[polygon->vertices[(edge + 1) % 3]];
                    const NaviVertex& a = vertices[polygon->vertices[edge]];
                    point = Scale(EmVector(a.x + b.x, a.y + b.y, a.z + b.z, 0.0f), 0.5f);
                } else {
                    point = GetCenter(polygon, vertices);
                }
                AddPoint(point);
            }
        }
        if (m_flags & kFlag_GoalOffMesh) {
            AddPoint(m_goal_on_mesh);
        }
        m_flags &= ~(kFlag_StartOffMesh | kFlag_GoalOffMesh);
    }
}

int NaviPath::IsFound() const {
    return m_flags & kFlag_Found;
}

int NaviPath::HasWay() const {
    return (m_flags & kFlag_Found) || m_steps.size() > 1;
}

int NaviPath::GetFlag4000() const {
    return m_flags & kFlag_Unknown4000;
}

size_t NaviPath::GetStepNum() const {
    return m_steps.size();
}

const NaviPath::Node* NaviPath::FindNode(const NaviPolygon* polygon) const {
    if (!polygon) {
        for (;;) {
        }
    }
    int index = static_cast<int>(m_mesh->data->GetIndex(polygon));
    if (index < 0 || index >= static_cast<int>(m_nodes.size())) {
        for (;;) {
        }
    }
    return &m_nodes[index];
}

NaviPath::Node* NaviPath::GetNode(const NaviPolygon* polygon) {
    if (!polygon) {
        for (;;) {
        }
    }
    int index = static_cast<int>(m_mesh->data->GetIndex(polygon));
    if (index < 0 || index >= static_cast<int>(m_nodes.size())) {
        for (;;) {
        }
    }
    return &m_nodes[index];
}

const NaviPolygon* NaviPath::GetStepPolygon(int index) const {
    return m_steps[index].polygon;
}

int NaviPath::GetStepEdge(int index) const {
    return m_steps[index].edge;
}

int NaviPath::GetPointNum() const {
    return m_point_num;
}

const EmVector& NaviPath::GetNextPointWithin(const EmVector& position, float radius_squared) {
    int num = m_point_num;
    if (num < 1) {
        if ((m_flags & (kFlag_Found | kFlag_KeepPosition)) == kFlag_KeepPosition) {
            return position;
        }
        if ((m_flags & (kFlag_StopOnMesh | kFlag_GoalOnMesh)) == kFlag_StopOnMesh) {
            return m_goal_on_mesh;
        }
        return m_goal;
    }
    if (m_point_index < 0) {
        m_point_index = 0;
    }
    while (m_point_index < num - 1) {
        const EmVector next = m_points[m_point_index + 1];
        const EmVector point = m_points[m_point_index];
        EmVector offset = Sub(position, point);
        EmVector way = Sub(next, point);
        EmVector done = Sub(position, point);
        if (way.x * done.x + way.z * done.z < 0.0f) {
            break;
        }
        if (offset.x * offset.x + offset.z * offset.z >= radius_squared) {
            break;
        }
        if (fabsf(offset.y) >= 2.0f) {
            break;
        }
        ++m_point_index;
    }
    if (m_point_index == num - 1 && LengthSquared(Sub(m_points[m_point_index], position)) <= radius_squared) {
        ++m_point_index;
    }
    if (m_point_index < num) {
        return m_points[m_point_index];
    }
    return GetLastPoint();
}

const EmVector& NaviPath::GetNextPoint(const EmVector& position) {
    return GetNextPointWithin(position, m_radius);
}

const EmVector& NaviPath::GetPoint(int index) const {
    return m_points[index];
}

const EmVector& NaviPath::GetLastPoint() const {
    if ((m_flags & kFlag_Found) && (m_flags & (kFlag_StopOnMesh | kFlag_GoalOnMesh)) != kFlag_StopOnMesh) {
        return m_goal;
    }
    return m_points[m_point_num - 1];
}

float NaviPath::GetDistance(const EmVector& position) const {
    if (m_point_num < 1) {
        return Length(Sub(m_goal, position));
    }
    float distance = 0.0f;
    const EmVector* previous = &position;
    int index = m_point_index < 0 ? 0 : m_point_index;
    const EmVector* point = &m_points[index];
    for (; index < m_point_num; ++index, ++point) {
        distance += Length(Sub(*previous, *point));
        previous = point;
    }
    return Length(Sub(*previous, m_goal)) + distance;
}

void NaviPath::SetAreaEnabled(const void* area, int enable) {
    std::vector<const NaviPolygon*> polygons;
    m_mesh->CollectPolygons(area, &polygons);
    // The original takes the mesh object itself for its data here, unlike everywhere else.
    if (enable) {
        for (auto it = polygons.begin(), end = polygons.end(); it != end; ++it) {
            const NaviPolygon* const& polygon = *it;
            m_nodes[reinterpret_cast<const NaviMeshData*>(m_mesh)->GetIndex(polygon)].flags &= ~Node::kFlag_Disabled;
        }
    } else {
        for (auto it = polygons.begin(), end = polygons.end(); it != end; ++it) {
            const NaviPolygon* const& polygon = *it;
            m_nodes[reinterpret_cast<const NaviMeshData*>(m_mesh)->GetIndex(polygon)].flags |= Node::kFlag_Disabled;
        }
    }
}

int NaviPath::IsNodeEnabled(int index) const {
    if (index >= 0 && index < static_cast<int>(m_nodes.size())) {
        return m_nodes[index].IsEnabled();
    }
    return 0;
}

int NaviPath::IsPolygonEnabled(const NaviPolygon* polygon) const {
    const Node* node = FindNode(polygon);
    if (node) {
        return node->IsEnabled();
    }
    return 0;
}

void NaviPath::SetWeightAround(const EmVector& center, float radius, float weight) {
    float radius_squared = radius * radius;
    const NaviMeshData* data = m_mesh->data;
    const NaviPolygon* polygon = data->GetPolygons();
    const NaviVertex* vertices = data->GetVertices();
    int num = data->polygon_num;
    for (int i = 0; i < num; ++i, ++polygon) {
        if (LengthSquared(Sub(GetCenter(polygon, vertices), center)) <= radius_squared) {
            m_nodes[i].weight = weight;
            m_flags |= kFlag_NeedSearch;
        }
    }
}

void NaviPath::SetNodeWeight(int index, float weight) {
    if (index >= 0) {
        m_nodes[index].weight = weight;
        m_flags |= kFlag_NeedSearch;
    }
}

void NaviPath::SetPolygonWeight(const NaviPolygon* polygon, float weight) {
    SetNodeWeight(static_cast<int>(m_mesh->data->GetIndex(polygon)), weight);
}

float NaviPath::GetNodeWeight(int index) const {
    if (index >= 0) {
        return m_nodes[index].weight;
    }
    return 0.0f;
}

float NaviPath::GetPolygonWeight(const NaviPolygon* polygon) const {
    return GetNodeWeight(static_cast<int>(m_mesh->data->GetIndex(polygon)));
}

void NaviPath::AddWeightAround(const EmVector& center, float radius, float weight) {
    float radius_squared = radius * radius;
    const NaviMeshData* data = m_mesh->data;
    const NaviPolygon* polygon = data->GetPolygons();
    const NaviVertex* vertices = data->GetVertices();
    int num = data->polygon_num;
    for (int i = 0; i < num; ++i, ++polygon) {
        if (LengthSquared(Sub(GetCenter(polygon, vertices), center)) <= radius_squared) {
            m_nodes[i].weight += weight;
            m_flags |= kFlag_NeedSearch;
        }
    }
}

void NaviPath::AddNodeWeight(int index, float weight) {
    if (index >= 0) {
        m_nodes[index].weight += weight;
        m_flags |= kFlag_NeedSearch;
    }
}

void NaviPath::AddPolygonWeight(const NaviPolygon* polygon, float weight) {
    AddNodeWeight(static_cast<int>(m_mesh->data->GetIndex(polygon)), weight);
}

void NaviPath::SetWeightOnlyAround(const EmVector& center, float radius, float weight) {
    float radius_squared = radius * radius;
    const NaviMeshData* data = m_mesh->data;
    const NaviPolygon* polygon = data->GetPolygons();
    const NaviVertex* vertices = data->GetVertices();
    std::vector<Node>::iterator node = m_nodes.begin();
    int num = data->polygon_num;
    for (int i = 0; i < num; ++i, ++polygon, ++node) {
        float value = LengthSquared(Sub(GetCenter(polygon, vertices), center)) <= radius_squared ? weight : 0.0f;
        if (value != node->weight) {
            node->weight = value;
            m_flags |= kFlag_NeedSearch;
        }
    }
}

void NaviPath::SetAllWeights(float weight) {
    for (Node& node : m_nodes) {
        if (weight != node.weight) {
            node.weight = weight;
            m_flags |= kFlag_NeedSearch;
        }
    }
}

void NaviPath::ResetNodes() {
    for (Node& node : m_nodes) {
        node.Reset();
    }
}

void NaviPath::SetNode(Node* node, Node* parent, int parent_edge, int edge, float cost, float total) {
    node->edge = static_cast<short>(edge);
    node->cost = cost;
    node->total = total;
    node->parent = parent;
    node->parent_edge = static_cast<short>(parent_edge);
}

void NaviPath::OpenNode(Node** list, Node* node, Node* parent, int parent_edge, int edge, float cost, float total) {
    if (!node->polygon->IsOpen()) {
        node->flags |= Node::kFlag_Done;
        return;
    }
    if (node->flags & Node::kFlag_Done) {
        if (cost >= node->cost) {
            return;
        }
        node->flags &= ~Node::kFlag_Done;
    }
    Node* previous = nullptr;
    Node* current = *list;
    while (current) {
        if (current == node) {
            if (cost >= node->cost) {
                return;
            }
            Node* rest = current->next;
            current = rest;
            if (previous) {
                previous->next = rest;
            } else {
                *list = rest;
            }
            node->next = nullptr;
        } else if (total < current->total) {
            Node* rest = node->next;
            if (previous) {
                node->next = previous->next;
                previous->next = node;
            } else {
                node->next = *list;
                *list = node;
            }
            SetNode(node, parent, parent_edge, edge, cost, total);
            for (Node* other = current->next; other; other = other->next) {
                if (other->next == node) {
                    other->next = rest;
                    break;
                }
            }
            return;
        } else {
            previous = current;
            current = current->next;
        }
    }
    if (previous) {
        if (previous->next) {
            return;
        }
        SetNode(node, parent, parent_edge, edge, cost, total);
        previous->next = node;
    } else {
        SetNode(node, parent, parent_edge, edge, cost, total);
        *list = node;
    }
    node->next = nullptr;
}

void NaviPath::InitFunnel(const EmVector* position, const Step* step, int index, Funnel* funnel, const NaviVertex* vertices) {
    const NaviPolygon* polygon = step->polygon;
    int edge = step->edge;
    funnel->left = ToVector(vertices[polygon->vertices[edge]]);
    funnel->left_index = index;
    funnel->right = ToVector(vertices[polygon->vertices[(edge + 1) % 3]]);
    funnel->right_index = index;
}

void NaviPath::GetSide(EmVector* left, EmVector* right, const EmVector* goal, const Step* step, int index, int num,
                       const NaviVertex* vertices) {
    if (index + 1 < num) {
        const NaviPolygon* polygon = step->polygon;
        int edge = step->edge;
        *left = ToVector(vertices[polygon->vertices[edge]]);
        *right = ToVector(vertices[polygon->vertices[(edge + 1) % 3]]);
    } else {
        *left = *goal;
        *right = *goal;
    }
}

int NaviPath::NarrowFunnel(const EmVector* position, const EmVector* left, const EmVector* right, int index, Funnel* funnel) {
    const float kSame = 3.7252903e-09f;
    if (GetSideOf(*position, *right, funnel->right) <= 0.0f) {
        if (LengthSquared(Sub(*position, funnel->right)) >= kSame && GetSideOf(*position, *right, funnel->left) <= 0.0f) {
            return 1;
        }
        funnel->right = *right;
        funnel->right_index = index;
    }
    if (GetSideOf(*position, *left, funnel->left) >= 0.0f) {
        if (LengthSquared(Sub(*position, funnel->left)) >= kSame && GetSideOf(*position, *left, funnel->right) >= 0.0f) {
            return 2;
        }
        funnel->left = *left;
        funnel->left_index = index;
    }
    return 0;
}

int NaviPath::ClipSide(const EmVector* position, const Step* step, int index, const Funnel* funnel,
                       const NaviVertex* vertices, EmVector* side) {
    const NaviPolygon* polygon = step->polygon;
    int edge = step->edge;
    EmVector left = ToVector(vertices[polygon->vertices[edge]]);
    EmVector right = ToVector(vertices[polygon->vertices[(edge + 1) % 3]]);
    side[0] = left;
    side[1] = right;
    float right_of_left = GetSideOf(*position, right, funnel->left);
    float left_of_right = GetSideOf(*position, left, funnel->right);
    int left_out = right_of_left > 0.0f ? 1 : 0;
    int both = left_out | 2;
    int result = left_of_right < 0.0f ? both : left_out;
    if (result != 0) {
        return result;
    }
    float left_of_left = GetSideOf(*position, left, funnel->left);
    float right_of_right = GetSideOf(*position, right, funnel->right);
    if (left_of_left > 0.0f) {
        side[0] = Add(Scale(Sub(right, left), left_of_left / (left_of_left - right_of_left)), left);
    }
    if (right_of_right < 0.0f) {
        side[1] = Add(Scale(Sub(left, right), right_of_right / (right_of_right - left_of_right)), right);
    }
    return 0;
}

void NaviPath::AddStep(const Node* node, Step* step, int edge) {
    if (node->parent) {
        AddStep(node->parent, step, node->parent_edge);
    }
    step->type = node->edge == -1 ? 2 : 0;
    step->polygon = node->polygon;
    step->edge = edge;
    m_steps.push_back(*step);
}

void NaviPath::ClipToPolygon(const NaviPolygon* polygon, const EmVector* from, const EmVector* to, EmVector* out) {
    const NaviVertex* vertices = m_mesh->data->GetVertices();
    EmVector corners[3] = {
        ToVector(vertices[polygon->vertices[0]]),
        ToVector(vertices[polygon->vertices[1]]),
        ToVector(vertices[polygon->vertices[2]]),
    };
    for (int i = 0; i < 3; ++i) {
        EmVector side = Sub(corners[(i + 1) % 3], corners[i]);
        EmVector ca = Cross(side, Sub(*from, corners[i]));
        EmVector cb = Cross(side, Sub(*to, corners[i]));
        if (Dot(ca, cb) <= 0.0f) {
            float la = Length(ca);
            float lb = Length(cb);
            *out = Add(Scale(Sub(*to, *from), la / (lb + la)), *from);
            return;
        }
    }
    *out = *to;
}

}  // namespace XG
