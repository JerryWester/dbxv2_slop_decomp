#pragma once
#include "XG/Api.h"
#include "Eva/EmMath.h"
#include <map>
#include <vector>

namespace XG {
namespace Eva {

class EmDrawContext;
class Model;

// GUESS: slot 4 rebuilds the node map after the base node changes.
class NodeHead {
public:
    virtual unsigned int GetNodeNum() const = 0;                 // [0]
    virtual const char* GetNodeName(unsigned int index) const = 0;  // [1]
    virtual int FindNodeIndex(const char* name) const;            // [2]
    virtual int GetBaseNodeIndex() const = 0;                     // [3]
    virtual void SetBaseNodeIndex(int index) = 0;                 // [4]
    virtual unsigned int GetNodeGroupNum() const = 0;             // [5]
    virtual unsigned int GetCRC32() const = 0;                    // [6]
    virtual unsigned int GetAdler32() const = 0;                   // [7]
    virtual unsigned long long GetAlignment() const = 0;           // [8]
    virtual unsigned long long GetSize() const = 0;                // [9]
    virtual NodeHead* Clone(void* storage) const = 0;              // [10]
    virtual void Release() { this->~NodeHead(); }                 // [11]
    virtual ~NodeHead() = default;                               // [12]
};

// Translation, rotation (quaternion) and scale of one node.
struct Transform {
    EmVector translate;  // 0x00
    EmVector rotate;     // 0x10
    EmVector scale;      // 0x20
};

// Hierarchy links of one node (indices, -1/0 for none). GUESS: field names.
struct Node {
    short parent;   // 0x0
    short child;    // 0x2
    short sibling;  // 0x4
    short unk6;
};

struct ESK_SOLVER_MERGE {
    unsigned char unk00[0x14];
};

class XGCORE_API SkeletonCore {
public:
    const Node& GetNode(unsigned int index) const;
    const char* GetNodeName(unsigned int index) const;
    int FindNodeIndex(const char* name) const;
    const Transform& GetNodeBindTransform(unsigned int index) const;
    const EmMatrix& GetOffsetMatrix(unsigned int index) const;
    unsigned int GetMirrorNum() const;
    unsigned int GetCRC32() const;
    unsigned int GetAdler32() const;

    unsigned char m_unk00[0xc];
    unsigned int m_node_count;          // 0x0c
    Node* m_nodes;                      // 0x10
    const char** m_node_names;          // 0x18
    Transform* m_bind_transforms;       // 0x20
    EmMatrix* m_offset_matrices;        // 0x28
    unsigned char m_unk30[0x10];
    unsigned int m_merge_count;         // 0x40
    ESK_SOLVER_MERGE* m_merges;         // 0x48
    void* m_mirror;                     // 0x50
    unsigned int m_crc32;               // 0x58
    unsigned int m_adler32;             // 0x5c
};

class XGCORE_API NodeMapManager {
public:
    NodeHead* m_head;  // 0x00
};

class Skeleton;
class SkeletonSocket;

class XGCORE_API SkeletonSocketManager {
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
    explicit SkeletonSocketManager(const Skeleton* skeleton);

    struct Entry {
        SkeletonSocket* socket;
        int owned;
    };

    const Skeleton* m_skeleton;
    std::vector<Entry> m_sockets;
};

XGCORE_API SkeletonSocket* CreateSkeletonSocket(const char* node_name, const char* name, const Transform& bind);
XGCORE_API SkeletonSocket* DuplicateSkeletonSocket(const SkeletonSocket* socket);

class XGCORE_API SkeletonSocket {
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

class XGCORE_API Skeleton {
public:
    const Node* GetNodes() const;
    const Node& GetNode(unsigned int index) const;
    const char* GetNodeName(unsigned int index) const;
    int FindNodeIndex(const char* name) const;
    void SetBaseNodeIndex(int index);
    const Transform& GetNodeLocalTransform(unsigned int index) const;
    const Transform& GetNodeGlobalTransform(unsigned int index) const;
    const EmMatrix& GetNodeGlobalMatrix(unsigned int index) const;
    const EmMatrix& GetNodeSkinMatrix(unsigned int index) const;
    const NodeMapManager& GetNodeMapManager() const;
    const SkeletonSocketManager& GetSocketManager() const;
    const NodeHead& GetNodeHead() const;
    void ResetNodeBindTransforms();
    void ResetNodeLocalTransforms();
    int HasModel(unsigned int slot) const;
    const Model* GetModel(unsigned int slot) const;

private:
    void SolveMerges();
    void SolveMerge(const ESK_SOLVER_MERGE& merge);

public:
    SkeletonCore* m_core;                      // 0x00
    // Models attached by slot. GUESS: owned says whether the skeleton deletes it.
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
    unsigned char* m_effective_nodes;          // 0x58
};

}  // namespace Eva
}  // namespace XG
