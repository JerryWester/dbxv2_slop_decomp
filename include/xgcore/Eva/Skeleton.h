#pragma once
#include "XG/Api.h"
#include "Eva/EmMath.h"
#include "Eva/NodeMapManager.h"
#include <atomic>
#include <map>
#include <unordered_map>
#include <vector>
#include "XG/NonCopyable.h"

namespace XG {
namespace Eva {

class EmDrawContext;
class Model;
class ModelGeometry;
class ModelGeometryGroup;
class ModelMeshGroup;
class Skeleton;
class SkeletonCoreStore;

struct ESK_HEADER {
    unsigned char unk00[0x10];
    unsigned int skeleton_offset;
    unsigned int model_offset;
    unsigned int sockets_offset;
};

XGCORE_API Skeleton* CreateSkeleton(const ESK_HEADER* header, unsigned int flags);
XGCORE_API Skeleton* DuplicateSkeleton(Skeleton* skeleton, unsigned int root);

// Translation, rotation (quaternion) and scale of one node.
struct Transform {
    EmVector translate;  // 0x00
    EmVector rotate;     // 0x10
    EmVector scale;      // 0x20

    Transform& operator*=(const Transform& local);  // this = this * local (sub_180010840)
};

// Hierarchy links of one node (indices, -1/0 for none). GUESS: field names.
struct Node {
    short parent;   // 0x0
    short child;    // 0x2
    short sibling;  // 0x4
    short unk6;
};

class SkeletonNodeMap {
public:
    SkeletonNodeMap(const Node* nodes, unsigned int count, unsigned int root);
    ~SkeletonNodeMap();
    SkeletonNodeMap(const SkeletonNodeMap&) = delete;
    SkeletonNodeMap& operator=(const SkeletonNodeMap&) = delete;

    const Node* m_nodes;
    unsigned int m_count;
    short* m_storage;
    short* m_old_to_new;
    short* m_new_to_old;

private:
    void AddSubtree(int index);
};

struct ESK_SOLVER_IK {
    unsigned char mode;
    unsigned char flags;
    short nodes[5];
};

struct ESK_SOLVER_MERGE {
    unsigned char mode;
    unsigned char flags;
    short nodes[3];
    float weights[3];
};

struct SkeletonNodeNameEqual {
    bool operator()(const std::string& a, const std::string& b) const;
};

class XGCORE_API SkeletonCore : public NonCopyable<SkeletonCore> {
    SkeletonCore& operator=(const SkeletonCore&) = delete;  // not exported

public:
    ~SkeletonCore();
    const Node& GetNode(unsigned int index) const;
    const char* GetNodeName(unsigned int index) const;
    int FindNodeIndex(const char* name) const;
    const Transform& GetNodeBindTransform(unsigned int index) const;
    const EmMatrix& GetOffsetMatrix(unsigned int index) const;
    unsigned int GetMirrorNum() const;
    unsigned int GetCRC32() const;
    unsigned int GetAdler32() const;

    unsigned int m_flags;
    std::atomic<int> m_ref_count;
    int m_base_node_index;              // 0x08
    unsigned int m_node_count;          // 0x0c
    Node* m_nodes;                      // 0x10
    const char** m_node_names;          // 0x18
    Transform* m_bind_transforms;       // 0x20
    EmMatrix* m_offset_matrices;        // 0x28
    unsigned int m_ik_count;
    ESK_SOLVER_IK* m_ik;
    unsigned int m_merge_count;         // 0x40
    ESK_SOLVER_MERGE* m_merges;         // 0x48
    void* m_mirror;                     // 0x50
    unsigned int m_crc32;               // 0x58
    unsigned int m_adler32;             // 0x5c

private:
    friend class SkeletonCoreStore;
    friend XGCORE_API Skeleton* DuplicateSkeleton(Skeleton*, unsigned int);
    SkeletonCore(const ESK_HEADER* header, unsigned int key);
    SkeletonCore(const SkeletonCore* core, const SkeletonNodeMap& map);
    std::unordered_map<std::string, int, std::hash<std::string>, SkeletonNodeNameEqual> m_name_indices;
};

unsigned long long sub_1800b1870(const ESK_HEADER* header);
unsigned long long sub_1800b19f0(const SkeletonCore* core, const SkeletonNodeMap& map);
SkeletonCore* sub_1800b1c20(SkeletonCore* core);

class Skeleton;
class SkeletonSocket;

class XGCORE_API SkeletonSocketManager : public NonCopyable<SkeletonSocketManager> {
    SkeletonSocketManager& operator=(const SkeletonSocketManager&) = delete;  // not exported

public:
    ~SkeletonSocketManager();

    unsigned int GetSocketNum() const;
    const SkeletonSocket* GetSocket(unsigned int index) const;
    int AddSocket(SkeletonSocket* socket, int owned);
    int RemoveSocket(unsigned int index);
    int FindSocketIndex(const char* name) const;
    void ResetSocketLocalTransforms();
    void CalcSocketGlobalTransforms();
    void CalcSocketGlobalMatrices();

private:
    friend class Skeleton;
    // Exported (0x1800b2ea0) and expanded in the constructor of Skeleton (0x1800ae954).
    explicit SkeletonSocketManager(const Skeleton* skeleton) : m_skeleton(skeleton) {}

    struct Entry {
        SkeletonSocket* socket;
        int owned;
    };

    const Skeleton* m_skeleton;
    std::vector<Entry> m_sockets;
};

XGCORE_API SkeletonSocket* CreateSkeletonSocket(const char* node_name, const char* name, const Transform& bind);
XGCORE_API SkeletonSocket* DuplicateSkeletonSocket(const SkeletonSocket* socket);

class XGCORE_API SkeletonSocket : public NonCopyable<SkeletonSocket> {
    SkeletonSocket& operator=(const SkeletonSocket&) = delete;  // not exported

public:
    const char* GetSocketName() const;
    int GetSocketIndex() const;
    const Transform& GetSocketBindTransform() const;
    const Transform& GetSocketLocalTransform() const;
    void ResetSocketLocalTransform();
    const Transform& GetSocketGlobalTransform() const;
    void CalcSocketGlobalTransform(const Transform& parent);
    void CalcSocketGlobalMatrix();

private:
    SkeletonSocket(const char* node_name, const char* name, const Transform& bind);
    static __declspec(noinline) SkeletonSocket* Allocate(const char* node_name, const char* name,
                                                        const Transform& bind);
    void SetSocketIndex(int index);

    friend SkeletonSocket* CreateSkeletonSocket(const char* node_name, const char* name, const Transform& bind);
    friend SkeletonSocket* DuplicateSkeletonSocket(const SkeletonSocket* socket);

public:
    const char* m_node_name;       // 0x00
    int m_node_index;              // 0x08
    const char* m_name;           // 0x10
    int m_index;                  // 0x18
    Transform m_bind;             // 0x20
    Transform m_local;            // 0x50
    Transform m_global;           // 0x80
    EmMatrix m_global_matrix;     // 0xb0
};

class XGCORE_API Skeleton : public NonCopyable<Skeleton> {
    Skeleton& operator=(const Skeleton&) = delete;  // not exported

public:
    ~Skeleton();
    SkeletonCore* GetCore();
    const SkeletonCore* GetCore() const;
    unsigned int GetNodeNum() const;
    const Node* GetNodes() const;
    const Node& GetNode(unsigned int index) const;
    const char* GetNodeName(unsigned int index) const;
    int FindNodeIndex(const char* name) const;
    int GetBaseNodeIndex() const;
    void SetBaseNodeIndex(int index);
    Transform* GetNodeBindTransforms();
    const Transform* GetNodeBindTransforms() const;
    Transform& GetNodeBindTransform(unsigned int index);
    const Transform& GetNodeBindTransform(unsigned int index) const;
    Transform* GetNodeLocalTransforms();
    const Transform* GetNodeLocalTransforms() const;
    Transform& GetNodeLocalTransform(unsigned int index);
    const Transform& GetNodeLocalTransform(unsigned int index) const;
    Transform* GetNodeGlobalTransforms();
    const Transform* GetNodeGlobalTransforms() const;
    Transform& GetNodeGlobalTransform(unsigned int index);
    const Transform& GetNodeGlobalTransform(unsigned int index) const;
    EmMatrix* GetNodeGlobalMatrices();
    const EmMatrix* GetNodeGlobalMatrices() const;
    EmMatrix& GetNodeGlobalMatrix(unsigned int index);
    const EmMatrix& GetNodeGlobalMatrix(unsigned int index) const;
    EmMatrix* GetNodeSkinMatrices();
    const EmMatrix* GetNodeSkinMatrices() const;
    EmMatrix& GetNodeSkinMatrix(unsigned int index);
    const EmMatrix& GetNodeSkinMatrix(unsigned int index) const;
    NodeMapManager& GetNodeMapManager();
    const NodeMapManager& GetNodeMapManager() const;
    SkeletonSocketManager& GetSocketManager();
    const SkeletonSocketManager& GetSocketManager() const;
    NodeHead& GetNodeHead();
    const NodeHead& GetNodeHead() const;
    void ResetNodeBindTransforms();
    void ResetNodeLocalTransforms();
    void CalcNodeGlobalTransforms();
    void SolveNodeGlobalTransforms();
    void CalcNodeGlobalTransformsPartial(unsigned int index);
    void CalcNodeGlobalMatrices();
    void CalcNodeSkinMatrices(int all_nodes);
    unsigned int GetModelNum() const;
    int HasModel(unsigned int slot) const;
    Model* GetModel(unsigned int slot);
    const Model* GetModel(unsigned int slot) const;
    int RegisterModel(Model* model, unsigned int slot, int owned);
    int UnregisterModel(unsigned int slot);

private:
    friend struct SkeletonWalk;
    friend XGCORE_API Skeleton* DuplicateSkeleton(Skeleton* skeleton, unsigned int root);
    friend Skeleton* sub_1800af730(SkeletonCore* core);
    explicit Skeleton(SkeletonCore* core);
    void SolveMerges();
    void SolveMerge(const ESK_SOLVER_MERGE& merge);
    void renderPost(EmDrawContext& context, const EmMatrix& matrix);
    void UpdateEffectiveNodes();
    static int MarkEffectiveNodes(const ModelGeometryGroup* group, std::vector<unsigned char>** nodes);
    struct ModelBinding {
        const SkeletonCore* core;
        unsigned int slot;
    };
    static int BindModel(Model* model, const ModelBinding& binding);
    static int BindMeshNodes(ModelMeshGroup* group, const ModelBinding& binding);

public:
    SkeletonCore* m_core;                      // 0x00
    // Models attached by slot.
    struct ModelEntry {
        Model* model;
        int owned;
    };
    std::map<unsigned int, ModelEntry> m_models;  // 0x08
    int m_base_node_index;                     // 0x18
    unsigned int m_node_count;                 // 0x1c
    Transform* m_bind_transforms;              // 0x20
    Transform* m_local_transforms;             // 0x28
    Transform* m_global_transforms;            // 0x30
    EmMatrix* m_global_matrices;               // 0x38
    EmMatrix* m_skin_matrices;                 // 0x40
    NodeMapManager* m_node_map_manager;        // 0x48
    SkeletonSocketManager* m_socket_manager;   // 0x50
    std::vector<unsigned char> m_effective_nodes;  // 0x58
};

#ifdef _MSC_VER
static_assert(sizeof(Skeleton) == 0x70, "Runtime skeleton size");
#endif

}  // namespace Eva
}  // namespace XG
