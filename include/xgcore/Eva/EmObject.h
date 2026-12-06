#pragma once
#include "XG/Api.h"
#include "Eva/EmMath.h"
#include "Eva/EmMotion.h"

namespace XG {
namespace Eva {

class EmDrawContext;
class EmMotion;
class EmNodeMapManager;

// All names below are GUESSES from the accessors.
struct EMO_HEADER;
struct EmTRS;
struct EmTRSNode;
struct EMO_MODEL_GROUP;

// One animated material value (0x90 bytes).
struct EmMaterialValue {
    unsigned int flags;    // 0x00
    int assigned;          // 0x04
    unsigned char unk08[0x88];
};

struct EMO_NODE {
    short parent;          // 0x00
    short child;           // 0x02
    short sibling;         // 0x04
    short unk06;           // 0x06
    unsigned char unk08;   // 0x08
    unsigned char unk09;   // 0x09
    unsigned short flags;  // 0x0a  0x8004: not calculated by calcLocalMatrixLinear
    float length;          // 0x0c  GUESS: bone length along local x, used by IK
    EmMatrix matrix;       // 0x10  rest pose relative to the parent
};

// The two IK solvers read the nodes from these fields. Names are GUESSES.
struct EMO_SOLVER_IK {
    unsigned char kind;    // 0x00  0: one bone, 2: two bones with up vector
    unsigned char flags;   // 0x01  1: flip the bend plane
    short root;            // 0x02
    short bone[2];         // 0x04
    short node_index;      // 0x08  end effector / target
    short up;              // 0x0a  up vector node (two bones)
};

// Blends one node between two others. Names are GUESSES.
struct EMO_SOLVER_MERGE {
    unsigned char unk00;
    unsigned char flags;   // 0x01  1: translate, 2: rotate, 4: scale
    short node;            // 0x02
    short a;               // 0x04
    short b;               // 0x06
    float weight_t;        // 0x08
    float weight_r;        // 0x0c
    float weight_s;        // 0x10
};

struct EMO_SOLVER_HEAD {
    unsigned short type;   // 0x00  0: IK, 1: merge
    unsigned short size;   // 0x02
    union {
        EMO_SOLVER_IK ik;        // 0x04
        EMO_SOLVER_MERGE merge;  // 0x04
    };
};


// Model group names of an EMO file.
struct EMO_MODEL_GROUP_HEAD {
    short count;                // 0x00
    short material_count;       // 0x02  <= 0: 256
    unsigned int name_offset;   // 0x04  u32 name offsets, from this struct
    unsigned int group_offset[1];  // 0x08  EMO_MODEL_GROUP of each group, from this struct

    const EMO_MODEL_GROUP* GetGroup(int index) const {
        return reinterpret_cast<const EMO_MODEL_GROUP*>(reinterpret_cast<const char*>(this) + group_offset[index]);
    }

    const unsigned int* GetNameTable() const {
        return reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(this) + name_offset);
    }
    // GUESS: takes the table the caller already looked up.
    const char* GetName(int index, const unsigned int* table) const {
        if (!table) table = GetNameTable();
        return reinterpret_cast<const char*>(this) + table[index];
    }
};

// Translation, rotation (quaternion) and scale of one node (0x30 bytes).
struct EmTRS {
    EmVector translate;  // 0x00
    EmQuat rotate;       // 0x10
    EmVector scale;      // 0x20
};

// Rest pose of one node in the EMO file (0x30 bytes).
struct EmTRSNode {
    short parent;          // 0x00  the header fields are copied from EMO_NODE
    short child;           // 0x02
    short sibling;         // 0x04
    short unk06;           // 0x06
    unsigned char unk08;   // 0x08
    unsigned char unk09;   // 0x09
    unsigned short flags;  // 0x0a
    float length;          // 0x0c
    EmVector translate;  // 0x10
    EmVector rotate;     // 0x20  quaternion
};

class EmModelGroupShared;

// EMO file header. Names are GUESSES.
struct EMO_HEADER {
    char signature[4];                   // 0x00  "#EMO"
    unsigned short endian;               // 0x04  0xfffe
    unsigned char unk06[6];
    unsigned int model_group_offset;     // 0x0c  EMO_MODEL_GROUP_HEAD
    unsigned int skeleton_offset;        // 0x10  EMO_NODE_HEAD
    unsigned int size;                   // 0x14  bytes to copy when the data is duplicated
};

class EmModelGroupShared;

// The parts of an object shared by its instances (0x68 bytes, followed by
// its TRS nodes, rest pose matrices and model groups).
class XGCORE_API EmObjectShared {
public:
    // mode 1 copies the file data so the caller can release it.
    static unsigned __int64 CalcHeapSize(const EMO_HEADER* header, unsigned int mode);
    EmObjectShared(const EMO_HEADER* header, unsigned int mode);
    ~EmObjectShared();

    int AddRef() { return ++ref_count; }
    int SubRef() { return --ref_count; }
    unsigned int GetCRC32() const { return crc32; }
    const EMO_NODE_HEAD* GetNodeHead() const { return node_head; }
    void SetPrev(EmObjectShared* p) { prev = p; }
    void SetNext(EmObjectShared* p) { next = p; }

    const EMO_HEADER* header;                       // 0x00
    const EMO_NODE_HEAD* node_head;                 // 0x08  also EMO_SOLVER_LIST
    const EMO_NODE* nodes;                          // 0x10
    const EmMatrix* palette;                        // 0x18  inverse bind matrices
    const EMO_MODEL_GROUP_HEAD* model_group_head;   // 0x20
    EmTRSNode* trs_nodes;                           // 0x28  index -1 is the root
    EmMatrix* local_matrices;                       // 0x30  rest pose
    EmModelGroupShared** model_groups;              // 0x38
    unsigned int node_count;                        // 0x40
    int model_group_count;                          // 0x44
    unsigned int material_count;                    // 0x48
    int ref_count;                                  // 0x4c
    EmObjectShared* prev;                           // 0x50
    EmObjectShared* next;                           // 0x58
    unsigned int crc32;                             // 0x60
    unsigned int crc32_2;                           // 0x64  GUESS: second half of the key
};

// One set of results of EmObject::Compile. Lists are at offsets from this struct.
struct XGCORE_API __declspec(align(16)) EmObjectCompiled {
    static EmObjectCompiled* Instantiate(const char* file, int line, const char* name, unsigned int nodes,
                                         unsigned int groups, unsigned int materials, void* heap);
    static unsigned long long CalcHeapSize(unsigned int nodes, unsigned int groups, unsigned int materials);
    void Uninstantiate();
    void Copy(const EmObjectCompiled* src, unsigned int flags);

    EmMatrix* GetBaseMatrix() const { return at<EmMatrix>(base_matrix); }
    EmMatrix* GetBaseInverseMatrix() const { return at<EmMatrix>(base_inverse_matrix); }
    EmMatrix* GetLocalMatrixList() const { return list<EmMatrix>(local_matrices); }
    EmMatrix* GetPaletteMatrixList() const { return list<EmMatrix>(palette_matrices); }
    int* GetModelIndexList() const { return list<int>(model_indices); }
    EmMaterialValue* GetMaterialValueList() const { return list<EmMaterialValue>(material_values); }
    int GetPaletteMatrixEnable() const { return palette_enable; }
    void SetPaletteMatrixEnable(int enable) { palette_enable = enable; }

    template <class T>
    T* at(unsigned int offset) const {
        return reinterpret_cast<T*>(reinterpret_cast<char*>(const_cast<EmObjectCompiled*>(this)) + offset);
    }
    template <class T>
    T* list(unsigned int offset) const { return offset ? at<T>(offset) : 0; }

    unsigned int base_matrix;          // 0x00
    unsigned int base_inverse_matrix;  // 0x04
    unsigned int local_matrices;       // 0x08
    unsigned int palette_matrices;     // 0x0c
    unsigned int model_indices;        // 0x10
    unsigned int material_values;      // 0x14
    unsigned int node_count;           // 0x18
    unsigned int model_group_count;    // 0x1c
    unsigned int material_count;       // 0x20
    int palette_enable;                // 0x24
    int use_heap;                      // 0x28  allocated by Instantiate, freed by Uninstantiate

protected:
    static void* operator new(unsigned __int64 size, const char* file, int line, const char* name,
                              unsigned int nodes, unsigned int groups, unsigned int materials);
    static void operator delete(void* p, const char* file, int line, const char* name, unsigned int nodes,
                                unsigned int groups, unsigned int materials);
    static void* operator new(unsigned __int64, void* heap) { return heap; }
    static void operator delete(void*, void*) {}
    static void operator delete(void* p);

private:
    EmObjectCompiled(unsigned int nodes, unsigned int groups, unsigned int materials, int use_heap);
};
typedef EmObjectCompiled EmObjectBuffer;

// One animated node value (0x40 bytes).
struct EmObjectValue {
    unsigned int flags;    // 0x00  0x10000000: solved by IK, 0x80000000: matrix calculated
    int assigned;          // 0x04
    unsigned char unk08[8];
    EmVector translate;    // 0x10
    EmVector rotate;       // 0x20  Euler angles in degrees
    EmVector scale;        // 0x30
};

class XGCORE_API EmMaterialContainer {
public:
    class Impl {
    public:
        virtual ~Impl();
        unsigned char unk08[0x14];
        int m_material_count;  // 0x1c
    };

    virtual ~EmMaterialContainer();

    Impl* m_impl;  // 0x08
};

class IEmObjectTraverser;
struct EmObjectCompiledPair;

// Only what EmObject reads. Names are GUESSES.
struct EMO_MESH_GROUP_INFO {
    unsigned char unk00[0x10];
    float min_x, min_y, min_z;  // 0x10
    unsigned char unk1c[4];
    float max_x, max_y, max_z;  // 0x20
};

struct EmMeshGroupShared {
    unsigned char unk00[8];
    const EMO_MESH_GROUP_INFO* info;  // 0x08
};

class EmMeshGroup {
public:
    const EmMeshGroupShared* m_shared;  // 0x00
};

struct EmModelShared {
    unsigned char unk00[4];
    short node_index;  // 0x04
};

class XGCORE_API EmModel {
public:
    ~EmModel();

    const EmModelShared* const* m_shared;  // 0x00
    EmMeshGroup** m_mesh_groups;           // 0x08
    int m_mesh_group_count;                // 0x10
};

class XGCORE_API EmModelGroup {
public:
    EmModelGroup(const EmModelGroupShared* shared, int index);
    ~EmModelGroup();
    static unsigned long long CalcHeapSize(const EmModelGroupShared* shared);
    void AssignMaterial(EmMaterialContainer* container);
    void Draw(EmDrawContext* context, const EmObjectCompiledPair* pair);

protected:
    friend class EmObject;
    void Accept(IEmObjectTraverser* traverser, const EmObjectCompiledPair* pair);

public:
    unsigned char unk00[8];
    EmModel** m_models;  // 0x08
    unsigned char unk10[4];
    int m_model_count;   // 0x14
};

struct EmObjectCompiledPair {
    const EmObjectCompiled* first;
    const EmObjectCompiled* second;
};

struct EmObjectConfig {
    enum DrawMode { };
    enum MotionMode {
        MOTION_KEEP = 1,  // GUESS: keep nodes the motion does not drive
    };
};

class IEmObjectRenderFunctor {
public:
    virtual void vf00() = 0;
    virtual void Render(EmDrawContext* context, class EmObject* object) = 0;
};

class IEmObjectTraverser {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual void vf02() = 0;
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void VisitObject(class EmObject* object, const EmObjectCompiledPair* pair) = 0;  // GUESS name
};

// Maps the nodes of a motion to the nodes of an object.
class IEmNodeMap {
public:
    virtual void vf00() const = 0;
    virtual int Map(int index) const = 0;  // GUESS: -1 when the motion lacks the node
    virtual int IsThrough() const = 0;     // GUESS: identity map
};

class XGCORE_API EmNodeMapManager {
public:
    static EmNodeMapManager* Instantiate(const char* file, int line, const char* name, const EMO_NODE_HEAD* head,
                                         void* heap);
    static unsigned long long CalcHeapSize(const EMO_NODE_HEAD* head);
    const IEmNodeMap* GetNodeMap(const EMO_NODE_HEAD* head);
};

// GUESS: inverse of a matrix. LTCG-private helper.
void EmMatrixInverse(EmMatrix* out, const EmMatrix* in);

class XGCORE_API EmObject {
public:
    virtual void Uninstantiate();
    virtual int CheckAssignMotion(int index) const;
    virtual int IsMotionAssigned() const;  // GUESS name; folded with a getter
    virtual ~EmObject();

    EmObject(const EmObjectShared* shared, unsigned int buffer_count);

    static EmObject* Instantiate(const char* file, int line, const char* name, const EMO_HEADER* header,
                                 unsigned int a, unsigned int b);
    static unsigned long long CalcHeapSize(const EmObjectShared* shared, unsigned int buffer_count);

    const EMO_HEADER* GetResource() const;
    const EMO_NODE_HEAD* GetNodeHead() const;
    const EMO_NODE* GetNodeList() const;
    const EmTRSNode* GetTRSNodeList() const;
    const EmTRS* GetTransformList() const;
    const EmObjectValue* GetValueList() const;
    int GetNodeCount() const;
    int GetModelGroupCount() const;
    int GetMaterialCount() const;
    int SearchNodeIndex(const char* name) const;
    int SearchNodeGroupIndex(const char* name) const;
    int SearchModelGroupIndex(const char* name) const;
    int GetModelId(int group) const;
    void SetModelId(int group, int id);
    int GetModelCount(int group) const;

    void AssignMaterial(EmMaterialContainer* container);
    void AssignMotion(const EmMotion* motion, EmObjectConfig::MotionMode mode);
    void ResetMotion();
    void Calculate();
    void Compile();
    void ResetCompiled();
    unsigned int GetCompiledCount() const;
    const EmObjectCompiled* GetCompiled(unsigned int index) const;
    void Traverse(IEmObjectTraverser* traverser);
    void Draw(EmObjectConfig::DrawMode mode);
    void Draw(EmDrawContext* context, EmObjectConfig::DrawMode mode);
    void DrawCompiled(const EmObjectCompiled* compiled, EmObjectConfig::DrawMode mode) const;
    void DrawCompiled(EmDrawContext* context, const EmObjectCompiled* compiled, EmObjectConfig::DrawMode mode) const;
    void DrawCompiled(const EmObjectCompiledPair* pair, EmObjectConfig::DrawMode mode) const;
    void DrawCompiled(EmDrawContext* context, const EmObjectCompiledPair* pair, EmObjectConfig::DrawMode mode) const;

    void GetBaseMatrix(EmMatrix& m) const;
    void SetBaseMatrix(const EmMatrix& m);
    void GetBasePosition(EmVector& v) const;
    void SetBasePosition(const EmVector& v);
    void SetBaseNodeIndex(int index);
    void GetLocalMatrix(EmMatrix& m, int index) const;
    void SetLocalMatrix(const EmMatrix& m, int index);
    void GetLocalPosition(EmVector& v, int index) const;
    void GetGlobalMatrix(EmMatrix& m, int index) const;
    void SetGlobalMatrix(const EmMatrix& m, int index);
    void GetGlobalPosition(EmVector& v, int index) const;

    int GetBoundingNodeIndex() const;
    void SetBoundingNodeIndex(int index);
    float GetBoundingRadius() const;
    float GetBoundingRadius2() const;
    void SetBoundingRadius(float radius);
    void GetBoundingLocalPosition(EmVector& v) const;
    void SetBoundingLocalPosition(const EmVector& v);
    void GetBoundingGlobalPosition(EmVector& v) const;
    void SetBoundingGlobalPosition(const EmVector& v);
    void CalcBoundingBoxInfo(EmVector& min, EmVector& max) const;

protected:
    friend class EmObjectManager;
    void tryChangeBuffer(unsigned int flags);
    void calcLocalMatrixRecursive(int index);
    int clmMain(int index);
    void calcLocalMatrixLinear();
    void recalcChildNode(int index);
    int recalcChildNodeMain(int index);
    int calcPaletteMatrix();
    void solveKinematics();
    void skIK(const EMO_SOLVER_HEAD* head);
    void skMerge(const EMO_SOLVER_HEAD* head);
    void skik1Bone(const EMO_SOLVER_IK* ik);
    void skik2Bone(const EMO_SOLVER_IK* ik);  // GUESS: empty
    void skik2BoneUpVector(const EMO_SOLVER_IK* ik);
    void assignMotionObject(const EmMotion* motion, EmObjectConfig::MotionMode mode);
    void resetMotionObject();
    void assignMotionMaterial(const EmMotion* motion, EmObjectConfig::MotionMode mode);
    void resetMotionMaterial();
    void drawNorm(const EmObjectCompiledPair* pair) const;
    void drawSm20(const EmObjectCompiledPair* pair) const;
    void drawContextNorm(EmDrawContext* context, const EmObjectCompiledPair* pair) const;
    void drawContextSm20(EmDrawContext* context, const EmObjectCompiledPair* pair) const;
    void drawPost(EmDrawContext* context);
    // The first argument receives the maximum (the callers pass 0xd0, 0xc0).
    void getBoundingBoxInfo(EmVector& max, EmVector& min) const;

    const EmObjectBuffer* getBuffer(int group) const { return m_buffers[group]; }
    template <class T>
    T* getList(int group, unsigned int offset) const {
        return offset ? reinterpret_cast<T*>(reinterpret_cast<char*>(const_cast<EmObjectBuffer*>(getBuffer(group))) + offset) : 0;
    }
    EmMatrix* getBaseMatrix(int group) const;
    EmMatrix* getBaseInverseMatrix(int group) const;
    EmMatrix* getLocalMatrixList(int group) const;
    EmMatrix* getPaletteMatrixList(int group) const;
    int* getModelIndexList(int group) const;
    EmMaterialValue* getMaterialValueList(int group) const;

    // GUESS: inlined everywhere the write buffer changes.
    __forceinline void setupBuffer(int index) {
        EmObjectCompiled* const& compiled = m_buffers[index];
        m_base_matrix = compiled->GetBaseMatrix();
        m_base_inverse_matrix = compiled->GetBaseInverseMatrix();
        m_local_matrices = compiled->GetLocalMatrixList();
        m_palette_matrices = m_shared->palette ? compiled->GetPaletteMatrixList() : 0;
        m_model_ids = compiled->GetModelIndexList();
        m_material_values = compiled->GetMaterialValueList();
    }

private:
    static void (EmObject::*const s_DrawMethodTable[])(const EmObjectCompiledPair*) const;
    static void (EmObject::*const s_DrawContextMethodTable[])(EmDrawContext*, const EmObjectCompiledPair*) const;
    static IEmObjectRenderFunctor* s_Renderer;

public:
    const EmObjectShared* m_shared;      // 0x10  (the vfptr is padded to 16)
    EmObjectCompiled** m_buffers;        // 0x18  ring of compiled buffers
    EmModelGroup** m_model_groups;       // 0x20
    EmTRS* m_transforms;                 // 0x28
    EmObjectValue* m_values;             // 0x30
    EmNodeMapManager* m_node_map_manager;  // 0x38
    EmMatrix* m_base_matrix;             // 0x40
    EmMatrix* m_base_inverse_matrix;     // 0x48
    EmMatrix* m_local_matrices;          // 0x50
    EmMatrix* m_palette_matrices;        // 0x58
    int* m_model_ids;                    // 0x60
    EmMaterialValue* m_material_values;  // 0x68
    int m_base_node_index;               // 0x70
    int m_node_count;                    // 0x74
    int m_model_group_count;             // 0x78
    int m_material_count;                // 0x7c
    int m_buffer_index;                  // 0x80  buffer being written
    int m_compiled_index;                // 0x84  last compiled buffer
    int m_prev_compiled_index;           // 0x88  the one before it
    unsigned int m_compiled_count;       // 0x8c  buffers in the ring
    unsigned int m_compiled_valid;       // 0x90  GUESS: buffers holding results
    int m_bounding_node_index;           // 0x94
    EmVector m_bounding_local_position;  // 0xa0
    float m_bounding_radius;             // 0xb0
    float m_bounding_radius2;            // 0xb4
    EmVector m_bounding_box_min;         // 0xc0
    EmVector m_bounding_box_max;         // 0xd0
    int m_compiled;                      // 0xe0  the write buffer holds this frame
    int m_motion_assigned;               // 0xe4
};

class EmObjectManager;

}  // namespace Eva
}  // namespace XG
