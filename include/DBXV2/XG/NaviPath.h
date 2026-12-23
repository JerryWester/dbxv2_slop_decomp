#pragma once
#include <cstddef>
#include <vector>
#include "Eva/EmMath.h"

namespace XG {

// The navigation mesh of a map file. GUESS: all names; the offsets come from
// the path search in NaviPath.
struct NaviVertex {
    int unknown00;
    float x, y, z;  // +0x04
    int unknown10;
};
static_assert(sizeof(NaviVertex) == 0x14, "NaviVertex");

struct NaviPolygon {
    enum { kFlag_Closed = 1 };

    // One side of the triangle.
    struct Edge {
        unsigned int flags;       // +0x00, kFlag_Closed: no way through
        float cost;               // +0x04
        unsigned short neighbor;  // +0x08, 0xffff: none
        short neighbor_edge;      // +0x0a, the same side seen from the neighbor
    };

    int IsOpen() const { return ~flags & kFlag_Closed; }
    // 0x14034cc70: whether the other polygon shares a side.
    int IsNeighbor(const struct NaviMesh* mesh, const NaviPolygon* other) const;

    unsigned int flags;          // +0x00
    float cost;                  // +0x04
    unsigned short vertices[3];  // +0x08
    unsigned short unknown0e;
    Edge edges[3];               // +0x10
    float edge_distances[3];     // +0x34, between the middles of two sides
    float plane[4];              // +0x40, the normal and the distance
    unsigned int link_offset;    // +0x50, from the start of the mesh data; links leave the mesh surface
};
static_assert(sizeof(NaviPolygon) == 0x54, "NaviPolygon");

struct NaviLinkList {
    short first;                 // +0x00
    short num;                   // +0x02
    short unknown04;
    unsigned short indices[1];   // +0x06
};

struct NaviLink {
    unsigned char unknown00[8];
    unsigned short vertex;  // +0x08
    unsigned char unknown0a[6];
};
static_assert(sizeof(NaviLink) == 0x10, "NaviLink");

struct NaviMeshData;
struct NaviMesh;

// The polygons of an area with a name.
struct NaviArea {
    const char* GetName(const NaviMeshData* data) const {
        return reinterpret_cast<const char*>(data) + name_offset;
    }

    unsigned int name_offset;  // +0x00, from the start of the mesh data
    unsigned int list_offset;  // +0x04, a number and the indices of the polygons, short
};

// A node of the tree over the mesh: a leaf holds polygons, another node cuts
// the space with an upright plane.
struct NaviTreeNode {
    enum { kFlag_Leaf = 1 };

    struct Split {
        float x, y, z, distance;    // +0x04
        unsigned int front_offset;  // +0x14, from the start of the mesh data
        unsigned int back_offset;   // +0x18
    };
    struct Leaf {
        short num;                  // +0x04
        short unknown06;
        unsigned short indices[1];  // +0x08
    };

    unsigned int flags;  // +0x00
    union {
        Split split;
        Leaf leaf;
    };
};

struct NaviMeshData {
    const char* GetName() const {
        return name_offset ? reinterpret_cast<const char*>(this) + name_offset : nullptr;
    }
    const NaviArea* GetAreas() const {
        return reinterpret_cast<const NaviArea*>(reinterpret_cast<const char*>(this) + area_offset);
    }
    const NaviPolygon* GetPolygons() const {
        return reinterpret_cast<const NaviPolygon*>(reinterpret_cast<const char*>(this) + polygon_offset);
    }
    const NaviPolygon* GetPolygon(int index) const {
        return reinterpret_cast<const NaviPolygon*>(reinterpret_cast<const char*>(this) + index * sizeof(NaviPolygon) +
                                                    polygon_offset);
    }
    const NaviVertex* GetVertices() const {
        return reinterpret_cast<const NaviVertex*>(reinterpret_cast<const char*>(this) + vertex_offset);
    }
    size_t GetIndex(const NaviPolygon* polygon) const {
        return (reinterpret_cast<size_t>(polygon) - polygon_offset - reinterpret_cast<size_t>(this)) / sizeof(NaviPolygon);
    }

    unsigned int name_offset;     // +0x00
    int polygon_num;              // +0x04
    unsigned int polygon_offset;  // +0x08
    int unknown0c;
    unsigned int vertex_offset;  // +0x10
    int unknown14;
    unsigned int link_offset;  // +0x18
    int area_num;              // +0x1c
    unsigned int area_offset;  // +0x20
    int unknown24;
    unsigned int tree_offset;  // +0x28, since version 0x20100 of the file
};

class NaviPath;

struct NaviMesh {
    NaviMesh(const NaviMeshData* mesh_data, unsigned int version) : data(mesh_data), tree(nullptr) {
        if (version >= 0x20100) {
            tree = reinterpret_cast<const NaviTreeNode*>(reinterpret_cast<const char*>(mesh_data) + mesh_data->tree_offset);
        }
    }

    const char* GetName() const { return data->GetName(); }

    // 0x14034b490: collects the polygons of an area.
    void CollectPolygons(const char* area, std::vector<const NaviPolygon*>* out) const;
    // 0x14034b580: the polygon a line meets first, or the one nearest to it.
    const NaviPolygon* FindPolygonOnLine(const NaviPath* path, const Eva::EmVector* from, const Eva::EmVector* to,
                                         float radius, float tolerance, float offset, float* rate,
                                         Eva::EmVector* nearest, int side) const;
    // 0x14034bea0: the polygon below a point.
    const NaviPolygon* FindPolygon(const NaviPath* path, const Eva::EmVector* from, float length, float radius,
                                   float tolerance, float offset, float* rate, Eva::EmVector* nearest) const;
    // 0x14034c610: the leaves of the tree around a point.
    void CollectLeaves(const Eva::EmVector* point, float radius, std::vector<const NaviTreeNode*>* out,
                       const NaviTreeNode* node) const;
    // 0x14034c710: whether a line meets the mesh.
    int IsOnMesh(const NaviPath* path, const Eva::EmVector* from, const Eva::EmVector* to, int side) const;

    const NaviMeshData* data;  // +0x00
    const NaviTreeNode* tree;  // +0x08
};
static_assert(sizeof(NaviMesh) == 0x10, "NaviMesh");

// The meshes of a file.
class NaviMeshFile {
public:
    struct Header {
        unsigned int magic;         // +0x00, GUESS
        unsigned int version;       // +0x04
        int unknown08[2];
        int mesh_num;               // +0x10
        unsigned int table_offset;  // +0x14, the offsets of the meshes
    };

    explicit NaviMeshFile(const Header* file);     // 0x14034b2e0
    ~NaviMeshFile();                               // 0x14034b3e0
    NaviMesh* FindMesh(const char* name) const;    // 0x14034b410
    void Clear();                                  // 0x14034cd00

private:
    void Load(const Header* file);

    const Header* m_file;               // +0x00
    std::vector<NaviMesh*> m_meshes;    // +0x08
};

// RTTI: NaviPath : NaviPathLayoutFixer, which has only the destructor.
class NaviPathLayoutFixer {
public:
    virtual ~NaviPathLayoutFixer() {}  // 0x14034d0e0
};

// A path over the navigation mesh of a map: start and goal, the search state
// of every polygon, the polygons found and the points to walk to.
// GUESS: names of the members and of the virtual functions.
class NaviPath : public NaviPathLayoutFixer {
public:
    enum Flag {
        kFlag_StartChanged = 0x1,
        kFlag_GoalChanged = 0x2,
        kFlag_NeedSearch = 0x4,
        kFlag_NeedPoints = 0x8,
        kFlag_StartOffMesh = 0x10,
        kFlag_GoalOffMesh = 0x20,
        kFlag_StartOnMesh = 0x40,
        kFlag_GoalOnMesh = 0x80,
        kFlag_KeepPosition = 0x100,
        kFlag_NarrowGoal = 0x200,
        kFlag_StopOnMesh = 0x400,
        kFlag_Unknown4000 = 0x4000,
        kFlag_Found = 0x8000,
    };

    // Search state of one polygon.
    struct Node {
        enum { kFlag_Done = 1, kFlag_Disabled = 0x10000 };

        int IsEnabled() const { return ~(flags >> 16) & 1; }
        void Reset() {
            flags &= kFlag_Disabled;
            cost = 10000000.0f;
            total = 10000000.0f;
            next = nullptr;
            parent = nullptr;
        }

        const NaviPolygon* polygon;  // +0x00
        float weight;                // +0x08
        float cost;                  // +0x0c
        float total;                 // +0x10, cost and the way still to go
        Node* next;                  // +0x18, list ordered by total
        Node* parent;                // +0x20
        short parent_edge;           // +0x28
        short edge;                  // +0x2a
        unsigned int flags;          // +0x2c
    };

    // One polygon of the found path.
    struct Step {
        const NaviPolygon* polygon;  // +0x00
        int edge;                    // +0x08
        int type;                    // +0x0c
    };

    // The view through the sides passed so far.
    struct Funnel {
        Eva::EmVector left;   // +0x00
        int left_index;       // +0x10
        Eva::EmVector right;  // +0x20
        int right_index;      // +0x30
    };

    NaviPath();            // 0x14034cf80
    ~NaviPath() override;  // 0x14034d060, inline in the .cpp

    virtual void SetMesh(const NaviMesh* mesh);                       // 0x14034f960
    virtual const NaviMesh* GetMesh() const;                          // folded, 0x140098f00
    virtual void SetRadius(float radius);                             // 0x14034faf0
    virtual float GetRadius() const;                                  // folded, 0x1402cc1c0
    virtual void SetHeightRange(float up, float down);                // 0x14034fb10
    virtual float GetHeightUp() const;                                // folded, 0x1402cc3b0
    virtual float GetHeightDown() const;                              // folded, 0x14017c470
    virtual void SetHeight(float height);                             // 0x14034fb00
    virtual float GetHeight() const;                                  // 0x14034f1e0
    virtual void SetStart(const Eva::EmVector& position);             // 0x14034fb30
    virtual void SetGoal(const Eva::EmVector& position);              // 0x14034f7a0
    virtual const Eva::EmVector& GetStart() const;                    // folded, 0x140251ed0
    virtual const Eva::EmVector& GetGoal() const;                     // 0x14034e670
    virtual int IsStartOnMesh() const;                                // 0x14034f360
    virtual int IsGoalOnMesh() const;                                 // 0x14034f200
    virtual void SetNarrowGoal(int enable);                           // 0x14034f780
    virtual int IsNarrowGoal() const;                                 // 0x14034f1f0
    virtual void SetKeepPosition(int enable);                         // 0x14034faa0
    virtual int IsKeepPosition() const;                               // 0x14034f350
    virtual void SetStopOnMesh(int enable);                           // 0x14034fa80
    virtual int IsStopOnMesh() const;                                 // 0x14034f340
    virtual void vf22();                                              // folded, 0x1401580d0
    virtual void vf23();                                              // folded, 0x1400eeca0
    virtual void Invalidate();                                        // 0x14034fb20
    virtual int Search(int nearest);                                  // 0x14034d510
    virtual void AddPoint(const Eva::EmVector& point);                // 0x14034d4a0
    virtual void MakePoints();                                        // 0x14034df20
    virtual int IsFound() const;                                      // 0x14034f270
    virtual int HasWay() const;                                       // 0x14034f310
    virtual int GetFlag4000() const;                                  // 0x14034f280
    virtual size_t GetStepNum() const;                                // 0x14034ea40
    virtual const Node* FindNode(const NaviPolygon* polygon) const;   // 0x14034e990
    virtual Node* GetNode(const NaviPolygon* polygon);                // folded with FindNode
    virtual const NaviPolygon* GetStepPolygon(int index) const;       // 0x14034ea20
    virtual int GetStepEdge(int index) const;                         // 0x14034ea60
    virtual void vf36();                                              // folded, 0x140107440
    virtual int GetPointNum() const;                                  // 0x14034ec90
    virtual const Eva::EmVector& GetNextPointWithin(const Eva::EmVector& position, float radius_squared);  // 0x14034ea90
    virtual const Eva::EmVector& GetNextPoint(const Eva::EmVector& position);                       // 0x14034ea80
    virtual const Eva::EmVector& GetPoint(int index) const;           // 0x14034ec80
    virtual int GetPointIndex() const;                                // folded, 0x140156500
    virtual const Eva::EmVector& GetLastPoint() const;                // 0x14034e960
    virtual float GetDistance(const Eva::EmVector& position) const;   // 0x14034e520
    virtual void SetAreaEnabled(const char* area, int enable);        // 0x14034f7e0
    virtual int IsNodeEnabled(int index) const;                       // 0x14034f290
    virtual int IsPolygonEnabled(const NaviPolygon* polygon) const;   // 0x14034f2e0
    virtual void SetWeightAround(const Eva::EmVector& center, float radius, float weight);  // 0x14034f5e0
    virtual void SetNodeWeight(int index, float weight);                                    // 0x14034f720
    virtual void SetPolygonWeight(const NaviPolygon* polygon, float weight);                // 0x14034f740
    virtual float GetNodeWeight(int index) const;                                           // 0x14034e610
    virtual float GetPolygonWeight(const NaviPolygon* polygon) const;                       // 0x14034e630
    virtual void AddWeightAround(const Eva::EmVector& center, float radius, float weight);  // 0x14034d120
    virtual void AddNodeWeight(int index, float weight);                                    // 0x14034d260
    virtual void AddPolygonWeight(const NaviPolygon* polygon, float weight);                // 0x14034d290
    virtual void SetWeightOnlyAround(const Eva::EmVector& center, float radius, float weight);  // 0x14034f460
    virtual void SetAllWeights(float weight);                                               // 0x14034f5b0
    virtual void ResetNodes();                                                              // 0x14034e110
    virtual void SetNode(Node* node, Node* parent, int parent_edge, int edge, float cost, float total);  // 0x14034fac0
    virtual void OpenNode(Node** list, Node* node, Node* parent, int parent_edge, int edge, float cost,
                          float total);  // 0x14034d2d0
    virtual void InitFunnel(const Eva::EmVector* position, const Step* step, int index, Funnel* funnel,
                            const NaviVertex* vertices);  // 0x14034eca0
    virtual void GetSide(Eva::EmVector* left, Eva::EmVector* right, const Eva::EmVector* goal, const Step* step, int index,
                         int num, const NaviVertex* vertices);  // 0x14034ed30
    virtual int NarrowFunnel(const Eva::EmVector* position, const Eva::EmVector* left, const Eva::EmVector* right,
                             int index, Funnel* funnel);  // 0x14034e380
    virtual int ClipSide(const Eva::EmVector* position, const Step* step, int index, const Funnel* funnel,
                         const NaviVertex* vertices, Eva::EmVector* side);  // 0x14034e160
    virtual void AddStep(const Node* node, Step* step, int edge);            // 0x14034f3d0
    virtual void ClipToPolygon(const NaviPolygon* polygon, const Eva::EmVector* from, const Eva::EmVector* to,
                               Eva::EmVector* out);  // 0x14034e680

private:
    const NaviMesh* m_mesh;                // +0x08
    unsigned int m_flags;                  // +0x10
    float m_radius;                        // +0x14
    float m_height;                        // +0x18
    float m_height_up;                     // +0x1c
    float m_height_down;                   // +0x20
    Eva::EmVector m_start;                 // +0x30
    Eva::EmVector m_goal;                  // +0x40
    Eva::EmVector m_start_on_mesh;         // +0x50
    Eva::EmVector m_goal_on_mesh;          // +0x60
    const NaviPolygon* m_start_polygon;    // +0x70
    const NaviPolygon* m_goal_polygon;     // +0x78
    std::vector<Node> m_nodes;             // +0x80, one per polygon
    float m_cost;                          // +0x98
    std::vector<Step> m_steps;             // +0xa0
    int m_point_num;                       // +0xb8
    int m_point_index;                     // +0xbc
    Eva::EmVector* m_points;               // +0xc0
    int m_interval;                        // +0xc8, calls between two searches
    int m_wait;                            // +0xcc
};
static_assert(sizeof(NaviPath::Node) == 0x30, "NaviPath::Node");
static_assert(sizeof(NaviPath) == 0xd0, "NaviPath");

}  // namespace XG
