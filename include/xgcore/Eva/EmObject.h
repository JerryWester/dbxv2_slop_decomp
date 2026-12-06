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

// One animated material value (0x90 bytes).
struct EmMaterialValue {
    unsigned int flags;    // 0x00
    int assigned;          // 0x04
    unsigned char unk08[0x88];
};

struct EMO_NODE {
    unsigned char unk00[0xa];
    unsigned short flags;  // 0x0a  0x8004: not calculated by calcLocalMatrixLinear
    unsigned char unk0c[0x44];
};

struct EMO_SOLVER_IK {
    unsigned char kind;    // 0x00  0: one bone, 2: two bones with up vector
    unsigned char unk01[7];
    short node_index;      // 0x08
};

struct EMO_SOLVER_HEAD {
    unsigned short type;   // 0x00  0: IK, 1: merge
    unsigned short size;   // 0x02
    EMO_SOLVER_IK ik;      // 0x04
};


// Model group names of an EMO file.
struct EMO_MODEL_GROUP_HEAD {
    short count;                // 0x00
    unsigned char unk02[2];
    unsigned int name_offset;   // 0x04  u32 name offsets, from this struct

    const unsigned int* GetNameTable() const {
        return reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(this) + name_offset);
    }
    // GUESS: takes the table the caller already looked up.
    const char* GetName(int index, const unsigned int* table) const {
        if (!table) table = GetNameTable();
        return reinterpret_cast<const char*>(this) + table[index];
    }
};

// The parts of an object shared by its instances.
struct EmObjectShared {
    const EMO_HEADER* header;                       // 0x00
    const EMO_NODE_HEAD* node_head;                 // 0x08  also EMO_SOLVER_LIST
    const EMO_NODE* nodes;                          // 0x10
    const void* palette;                            // 0x18
    const EMO_MODEL_GROUP_HEAD* model_group_head;   // 0x20
    const EmTRSNode* trs_nodes;                     // 0x28
};

// Offsets (from this struct) of the per-model-group lists.
struct EmObjectBuffer {
    unsigned int base_matrix;          // 0x00
    unsigned int base_inverse_matrix;  // 0x04
    unsigned int local_matrices;       // 0x08
    unsigned int palette_matrices;     // 0x0c
    unsigned int model_indices;        // 0x10
    unsigned int material_values;      // 0x14
};

// One animated node value (0x40 bytes).
struct EmObjectValue {
    unsigned int flags;    // 0x00  0x10000000: solved by IK
    int assigned;          // 0x04
    unsigned char unk08[0x38];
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

class XGCORE_API EmModelGroup {
public:
    void AssignMaterial(EmMaterialContainer* container);

    unsigned char unk00[0x14];
    int m_model_count;  // 0x14
};

struct EmObjectCompiled;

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

class IEmObjectTraverser;

// GUESS: inverse of a matrix. LTCG-private helper.
void EmMatrixInverse(EmMatrix* out, const EmMatrix* in);

class XGCORE_API EmObject {
public:
    virtual ~EmObject();
    virtual int CheckAssignMotion(int index) const;
    virtual void Uninstantiate();

    static EmObject* Instantiate(const char* file, int line, const char* name, const EMO_HEADER* header,
                                 unsigned int a, unsigned int b);

    const EMO_HEADER* GetResource() const;
    const EMO_NODE_HEAD* GetNodeHead() const;
    const EMO_NODE* GetNodeList() const;
    const EmTRSNode* GetTRSNodeList() const;
    const EmTRS* GetTransformList() const;
    const EmObjectValue* GetValueList() const;
    int GetNodeCount() const;
    int GetMaterialCount() const;
    int SearchNodeIndex(const char* name) const;
    int SearchNodeGroupIndex(const char* name) const;
    int SearchModelGroupIndex(const char* name) const;
    int GetModelId(int group) const;
    int GetModelCount(int group) const;

    void AssignMaterial(EmMaterialContainer* container);
    void Calculate();
    void ResetCompiled();
    unsigned int GetCompiledCount() const;
    void Draw(EmDrawContext* context, EmObjectConfig::DrawMode mode);
    void DrawCompiled(const EmObjectCompiled* compiled, EmObjectConfig::DrawMode mode) const;
    void DrawCompiled(EmDrawContext* context, const EmObjectCompiled* compiled, EmObjectConfig::DrawMode mode) const;
    void DrawCompiled(const EmObjectCompiledPair* pair, EmObjectConfig::DrawMode mode) const;
    void DrawCompiled(EmDrawContext* context, const EmObjectCompiledPair* pair, EmObjectConfig::DrawMode mode) const;

    void GetBaseMatrix(EmMatrix& m) const;
    void GetBasePosition(EmVector& v) const;
    void SetBasePosition(const EmVector& v);
    void SetBaseNodeIndex(int index);
    void GetLocalMatrix(EmMatrix& m, int index) const;
    void GetLocalPosition(EmVector& v, int index) const;

    int GetBoundingNodeIndex() const;
    float GetBoundingRadius() const;
    float GetBoundingRadius2() const;
    void SetBoundingRadius(float radius);
    void GetBoundingLocalPosition(EmVector& v) const;
    void SetBoundingLocalPosition(const EmVector& v);
    void CalcBoundingBoxInfo(EmVector& min, EmVector& max) const;

protected:
    void tryChangeBuffer(unsigned int flags);
    int clmMain(int index);
    void calcLocalMatrixLinear();
    void solveKinematics();
    void skIK(const EMO_SOLVER_HEAD* head);
    void skMerge(const EMO_SOLVER_HEAD* head);
    void skik1Bone(const EMO_SOLVER_IK* ik);
    void skik2Bone(const EMO_SOLVER_IK* ik);  // GUESS: empty
    void skik2BoneUpVector(const EMO_SOLVER_IK* ik);
    void resetMotionObject();
    void assignMotionMaterial(const EmMotion* motion, EmObjectConfig::MotionMode mode);
    void resetMotionMaterial();
    void drawNorm(const EmObjectCompiledPair* pair) const;
    void drawSm20(const EmObjectCompiledPair* pair) const;
    void drawContextNorm(EmDrawContext* context, const EmObjectCompiledPair* pair) const;
    void drawContextSm20(EmDrawContext* context, const EmObjectCompiledPair* pair) const;
    void drawPost(EmDrawContext* context);
    void getBoundingBoxInfo(EmVector& min, EmVector& max) const;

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

private:
    static void (EmObject::*const s_DrawMethodTable[])(const EmObjectCompiledPair*) const;
    static void (EmObject::*const s_DrawContextMethodTable[])(EmDrawContext*, const EmObjectCompiledPair*) const;
    static IEmObjectRenderFunctor* s_Renderer;

public:
    const EmObjectShared* m_shared;      // 0x10  (the vfptr is padded to 16)
    EmObjectBuffer** m_buffers;          // 0x18  per model group
    EmModelGroup** m_model_groups;       // 0x20
    EmTRS* m_transforms;                 // 0x28
    EmObjectValue* m_values;             // 0x30
    EmNodeMapManager* m_node_map_manager;  // 0x38
    EmMatrix* m_base_matrix;             // 0x40
    EmMatrix* m_base_inverse_matrix;     // 0x48
    EmMatrix* m_local_matrices;          // 0x50
    void* m_unk58;
    int* m_model_ids;                    // 0x60
    EmMaterialValue* m_material_values;  // 0x68
    int m_base_node_index;               // 0x70
    int m_node_count;                    // 0x74
    int m_model_group_count;             // 0x78
    int m_material_count;                // 0x7c
    int m_unk80;
    int m_compiled_index[2];             // 0x84
    unsigned int m_compiled_count;       // 0x8c
    int m_unk90;
    int m_bounding_node_index;           // 0x94
    unsigned char m_unk98[8];
    EmVector m_bounding_local_position;  // 0xa0
    float m_bounding_radius;             // 0xb0
    float m_bounding_radius2;            // 0xb4
    unsigned char m_unkb8[0x28];
    int m_unke0;
    int m_motion_assigned;               // 0xe4
};

class XGCORE_API EmObjectManager {
public:
    static EmObjectManager* GetInstance();
    EmObject* CreateObject(const EMO_HEADER* header, unsigned int a, unsigned int b);
};

}  // namespace Eva
}  // namespace XG
