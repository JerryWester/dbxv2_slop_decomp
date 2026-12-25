#pragma once
// The motion of a map object model: a motion of the engine, or a simple table
// of keys from the map file. No RTTI; all names are GUESSES.
#include <vector>

#include "Eva/EmMath.h"

namespace XG {

namespace Eva {
class EmMotion;
class EmObject;
class Skeleton;
}  // namespace Eva

// The motions of a map file. An offset of 0 stands for nothing.
struct MapMotionData {
    struct Key {
        float m_frame;
        float m_value;
    };
    // One number over time.
    struct Curve {
        const Key* GetKeys() const {
            return m_key_offset ? reinterpret_cast<const Key*>(reinterpret_cast<const char*>(this) + m_key_offset) : nullptr;
        }

        unsigned short m_flags;  // 1: linear, 2: smooth, otherwise steps
        short m_key_num;
        unsigned int m_key_offset;
    };
    // The place of one node: three curves for the position, then three for the rotation,
    // or the first three alone.
    struct Track {
        const Curve* GetCurves() const {
            return m_curve_offset ? reinterpret_cast<const Curve*>(reinterpret_cast<const char*>(this) + m_curve_offset)
                                  : nullptr;
        }

        unsigned int m_flags;  // 0: both, 1: position, 2: rotation
        unsigned int m_curve_offset;
    };
    struct Motion {
        const Track* GetTracks() const {
            return m_track_offset ? reinterpret_cast<const Track*>(reinterpret_cast<const char*>(this) + m_track_offset)
                                  : nullptr;
        }

        float m_frame_num;
        unsigned int m_track_offset;  // one track for each node
    };
    struct Node {
        const char* GetName() const {
            return m_name_offset ? reinterpret_cast<const char*>(this) + m_name_offset : nullptr;
        }

        unsigned int m_name_offset;
        unsigned int m_flags;  // 0: under the parent, 1: local, 2: global; 4: the children move along
    };

    const Node* GetNodes() const {
        return m_node_offset ? reinterpret_cast<const Node*>(reinterpret_cast<const char*>(this) + m_node_offset) : nullptr;
    }
    const Motion* GetMotions() const {
        return m_motion_offset ? reinterpret_cast<const Motion*>(reinterpret_cast<const char*>(this) + m_motion_offset)
                               : nullptr;
    }

    short m_node_num;
    short m_motion_num;
    unsigned int m_node_offset;
    unsigned int m_motion_offset;
};

class MapMotion {
public:
    MapMotion();   // 0x140327600
    ~MapMotion();  // 0x140327620

    void SetMotion(Eva::EmMotion* motion);      // 0x140329a60, takes it over
    void SetData(const MapMotionData* data);    // 0x140329ab0
    void Clear();                               // 0x140329b00

    int GetNum() const;                    // 0x140329320
    int GetKind() const;                   // 0x140329350, 0 for nodes, 3 for materials, -1 for none
    float GetFrameCount(int id) const;     // 0x1403290c0
    float GetFrameCount() const;           // 0x1403291f0
    void SetFrame(float frame);            // 0x140329b40
    void SetId(int id);                    // 0x140329b60
    int GetId() const { return m_id; }
    float GetFrame() const { return m_frame; }
    // Goes over from the motion before to this one, 1 is all of this one.
    void Calculate(float weight);          // 0x140328e20

    // The node of the model for each node of the data, -1 for none.
    void BindNodes(Eva::EmObject* object, std::vector<short>& nodes) const;      // 0x140328b10
    void BindNodes(Eva::Skeleton* skeleton, std::vector<short>& nodes) const;  // 0x140328ca0

    int Apply(Eva::EmObject* object, const std::vector<short>& nodes) const;      // 0x140327760
    int Apply(Eva::Skeleton* skeleton, const std::vector<short>& nodes) const;  // 0x140327b20
    int Apply(std::vector<Eva::EmObject*> objects, const std::vector<std::vector<short>>& nodes) const;  // 0x140327de0
    int Apply(std::vector<Eva::Skeleton*> skeletons, const std::vector<std::vector<short>>& nodes) const;  // 0x1403284f0
    int ApplyMaterial(Eva::EmObject* object) const;      // 0x140327670
    int ApplyMaterial(Eva::Skeleton* skeleton) const;  // 0x1403276d0

private:
    // Inline, in the source file.
    void Reset();
    int CountMotions() const;

    int CalcMatrix(const MapMotionData::Track* track, float frame, Eva::EmMatrix& matrix) const;  // 0x140328f10
    float CalcValue(const MapMotionData::Curve* curve, float frame) const;                        // 0x140329390
    // These set one node and carry its children along.
    void SetGlobal(Eva::EmObject* object, const Eva::EmMatrix& matrix, int node) const;      // 0x140329470
    void SetLocal(Eva::EmObject* object, const Eva::EmMatrix& matrix, int node) const;       // 0x140329580
    void SetGlobal(Eva::Skeleton* skeleton, const Eva::EmMatrix& matrix, int node) const;  // 0x140329690
    void MoveNodes(Eva::EmObject* object, const Eva::EmMatrix& matrix, int node) const;      // 0x140329820
    void MoveNodes(Eva::Skeleton* skeleton, const Eva::EmMatrix& matrix, int node) const;  // 0x140329930

    Eva::EmMotion* m_motion;
    Eva::EmMotion* m_last_motion;  // +0x08, exists while two motions are mixed
    const MapMotionData* m_data;   // +0x10
    int m_id;                      // +0x18
    float m_frame;                 // +0x1c
    float m_weight;                // +0x20
};
static_assert(sizeof(MapMotion) == 0x28, "MapMotion");

}  // namespace XG
