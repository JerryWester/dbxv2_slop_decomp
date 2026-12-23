#pragma once

namespace XG {
namespace Game {
namespace Common {

// The file of the secondary motion of a model ("#SCD"): bodies that follow
// nodes, joints between them and forces. A header of 16 bytes is followed by
// chunks up to "END0". Every chunk starts with its tag and the distance to the
// next chunk; name offsets count from the start of the chunk to a text that ends
// with a zero and names a node. All fields are 4 bytes. If bit 0 of `swap` is
// set, everything but the tags is big-endian. Lengths are multiplied by the scale
// of the model. Read by CharaAttachPhysics::Setup.
//
// What the numbers do, proven by the code that uses them:
// - CFG, first number: the drag does not grow above this speed of the model
//   (10 without the chunk). Second number: the share of the model's change of
//   speed and turn that is given to every free body.
// - Drag: from 3 length units per second on it works against the speed of the
//   model, with one factor of the body; below that against the body's own speed
//   if this is 3 or more, with the other factor. impulse = factor x mass x speed
//   x 30 / rate, where rate is the number of updates per second.
// - Distance joint and spring: a length below 0 means the present distance.
// - Spring: for the present distance the game passes the two points in the space
//   of the world, otherwise in the space of each body. GUESS: a mistake of the game.
//
// GUESS: names. unknownNN has the offset in the chunk.
struct ScdHeader {
    char magic[4];  // "#SCD"
    unsigned char unknown4[2];
    // With 1 the bodies are ScdBody1_0 to ScdBody1_5 ("BDY0" to "BDY5"), with any
    // other value ScdBody ("BDY0" and "BDY1").
    unsigned char version;  // +0x6
    unsigned char unknown7;
    unsigned char swap;  // +0x8, bit 0
    unsigned char unknown9[7];
};
static_assert(sizeof(ScdHeader) == 0x10, "ScdHeader");

struct ScdChunk {
    unsigned int tag;
    unsigned int size;  // to the next chunk
};

// "CFG0" and "CFG1": two numbers of the whole model; "CFG0" ends after the first
// and leaves the second at 0.
struct ScdConfig : ScdChunk {
    float max_drag_speed;  // +0x08, see CharaAttachPhysics
    float inertia;         // +0x0c
};

// The shape of a body.
//   kind 1: a box; size[0..2] are half of its edges
//   kind 2: a sphere; size[0] is the radius
//   kind 3: a convex shape made from the point size[1..3]; not understood
//   kind 4: a capsule along the y axis; size[0] is the radius, size[2] and size[5]
//           are the heights of its two ends
// The scale of the node goes into the size.
struct ScdShape {
    int kind;
    float offset[3];    // length
    float rotation[3];  // degrees
    float size[7];      // length
};
struct ScdShapeRadius {
    int kind;
    float radius;  // by which a box is rounded, not scaled; ScdShape stands for 0.05
    float offset[3];
    float rotation[3];
    float size[7];
};

// Flags of a body.
enum {
    SCD_BODY_UNKNOWN3 = 3,  // 0 turns freely, 1 not about its axis, 2 and 3 only about it, within its angles
    SCD_BODY_UNKNOWN4 = 4,  // the center stays at its place under the parent node
};

// What SecondaryBody::Create does with the numbers of a body:
//   mass            a negative one is a density
//   friction        of a moving and a resting body, restitution: the material
//   center_offset   moves the center of mass
//   inertia_factor  multiplies the moments of inertia
//   filter, quality, damping, turn_damping and gravity_factor go to the physics
//                   library; the names are guesses from their places there

// Bodies of version 1. Each kind adds fields to the one before. The mass is
// multiplied by the third power of the scale. `motion`: 4 and 5 stand for the
// kinds 1 and 0 of SecondaryBodyParam, all others for 2.

// "BDY0"
struct ScdBody1_0 : ScdChunk {
    unsigned int name;
    float axis[3];   // +0x0c, the limits of the turn are -180 and 180 degrees
    ScdShape shape;  // +0x18
    int motion;      // +0x50
    int filter;
    float mass;  // +0x58
    float friction;
    float restitution;
    float unread64;
    float damping;
    float turn_damping;
    float gravity_factor;
    float center_offset[3];  // length
    float inertia_factor_x;
    float inertia_factor_y;
    float inertia_factor_z;
};
static_assert(sizeof(ScdBody1_0) == 0x8c, "ScdBody1_0");

// "BDY1"
struct ScdBody1_1 : ScdChunk {
    unsigned int name;
    float axis[3];   // +0x0c
    ScdShape shape;  // +0x18
    int motion;      // +0x50
    int filter;
    float mass;  // +0x58
    float friction;
    float restitution;
    float unread64;
    float damping;
    float turn_damping;
    float gravity_factor;
    float unknown74;     // new
    float center_offset[3];  // length
    float inertia_factor_x;
    float inertia_factor_y;
    float inertia_factor_z;
};
static_assert(sizeof(ScdBody1_1) == 0x90, "ScdBody1_1");

// "BDY2"
struct ScdBody1_2 : ScdChunk {
    unsigned int name;
    unsigned int flags;  // +0x0c, new
    float axis[3];       // +0x10
    ScdShape shape;      // +0x1c
    int motion;          // +0x54
    int filter;
    float mass;  // +0x5c
    float friction;
    float restitution;
    float unread68;
    float damping;
    float turn_damping;
    float gravity_factor;
    float unknown78;
    float center_offset[3];  // length
    float inertia_factor_x;
    float inertia_factor_y;
    float inertia_factor_z;
};
static_assert(sizeof(ScdBody1_2) == 0x94, "ScdBody1_2");

// "BDY3"
struct ScdBody1_3 : ScdChunk {
    unsigned int name;
    unsigned int flags;  // +0x0c
    float axis[3];       // +0x10
    float max_angle;     // +0x1c, degrees, new
    float min_angle;     // +0x20, degrees, new
    ScdShape shape;      // +0x24
    int motion;          // +0x5c
    int filter;
    float mass;  // +0x64
    float friction;
    float restitution;
    float unread70;
    float damping;
    float turn_damping;
    float gravity_factor;
    float unknown80;
    float center_offset[3];  // length
    float inertia_factor_x;
    float inertia_factor_y;
    float inertia_factor_z;
};
static_assert(sizeof(ScdBody1_3) == 0x9c, "ScdBody1_3");

// "BDY4"
struct ScdBody1_4 : ScdChunk {
    unsigned int name;
    unsigned int flags;    // +0x0c
    float axis[3];         // +0x10
    float max_angle;       // +0x1c, degrees
    float min_angle;       // +0x20, degrees
    ScdShapeRadius shape;  // +0x24
    int motion;            // +0x60
    int filter;
    float mass;  // +0x68
    float friction;
    float restitution;
    float unread74;
    float damping;
    float turn_damping;
    float gravity_factor;
    float unknown84;
    float unknown88;     // new
    float center_offset[3];  // length
    float inertia_factor_x;
    float inertia_factor_y;
    float inertia_factor_z;
};
static_assert(sizeof(ScdBody1_4) == 0xa4, "ScdBody1_4");

// "BDY5"
struct ScdBody1_5 : ScdChunk {
    unsigned int name;
    unsigned int flags;    // +0x0c
    float center[3];       // +0x10, new
    float axis[3];         // +0x1c
    float max_angle;       // +0x28, degrees
    float min_angle;       // +0x2c, degrees
    ScdShapeRadius shape;  // +0x30
    int motion;            // +0x6c
    int filter;
    float mass;  // +0x74
    float friction;
    float restitution;
    float unread80;
    float damping;
    float turn_damping;
    float gravity_factor;
    float unknown90;
    float unknown94;
    float center_offset[3];  // length
    float inertia_factor_x;
    float inertia_factor_y;
    float inertia_factor_z;
};
static_assert(sizeof(ScdBody1_5) == 0xb0, "ScdBody1_5");

// Bodies of the other versions, "BDY0" and "BDY1". Here `motion` is the kind of
// SecondaryBodyParam itself. "BDY0" ignores unknown70 and takes 0.
struct ScdBody : ScdChunk {
    unsigned int name;
    unsigned int flags;    // +0x0c
    float center[3];       // +0x10
    float axis[3];         // +0x1c
    float max_angle;       // +0x28, degrees
    float min_angle;       // +0x2c, degrees
    ScdShapeRadius shape;  // +0x30
    int motion;            // +0x6c
    int quality;
    int filter;
    float mass;          // +0x78
    float unknown7c[4];  // friction, that of a resting body, restitution, damping
    float turn_damping;
    float unknown90[4];  // gravity_factor, a factor that is 1 in version 1, two unknown ones
    float center_offset[3];  // length
    float inertia_factor_x;
    float inertia_factor_y;
    float inertia_factor_z;
};
static_assert(sizeof(ScdBody) == 0xb8, "ScdBody");

// Joints. Kinds:
//   0: nothing more
//   1: numbers[0]
//   2: numbers[0..5]
//   3 and 6: two axes for each body; the second is made to stand at right
//            angles to the first.
struct ScdJoint : ScdChunk {
    unsigned int name[2];  // +0x08, the two bodies
    int kind;              // +0x10
    float pivot[2][3];     // +0x14, length
    float stabilization;  // +0x2c, GUESS: name
    float limit;  // +0x30, the joint breaks above it; 0 for never
    union {
        float numbers[6];  // +0x34
        struct {
            float axis[2][3];         // +0x34, the first one of each body
            float second_axis[2][3];  // +0x4c
        };
    };
};
static_assert(sizeof(ScdJoint) == 0x64, "ScdJoint");

// "SCR0"
struct ScdJoint0 : ScdJoint {
    float max_angle;  // +0x64, about `axis`, degrees; kind 3 and 6
    float min_angle;
    float plane_max;  // +0x6c, degrees; kind 6
    float plane_min;
    float cone_max;
};
static_assert(sizeof(ScdJoint0) == 0x78, "ScdJoint0");

// "SCR1"
struct ScdJoint1 : ScdJoint {
    float limits[4];  // +0x64, see SecondaryConstraintParam; kind 3 and 6
    float plane_max;  // +0x74, degrees; the rest: kind 6
    float plane_min;
    float cone_max;
    int unknown80;
};
static_assert(sizeof(ScdJoint1) == 0x84, "ScdJoint1");

// "SCR2"
struct ScdJoint2 : ScdJoint {
    float limits[4];  // +0x64, see SecondaryConstraintParam; kind 3 and 6
    float plane_max;     // +0x74, degrees; kind 6
    float plane_min;     // kind 6
    float cone_max;      // kind 6
    int unknown80;       // kind 6
    int unknown84;       // kind 3 and 6
    float unknown88[4];  // kind 3 and 6
    float unknown98;     // kind 6
    float unknown9c;     // kind 6
};
static_assert(sizeof(ScdJoint2) == 0xa0, "ScdJoint2");

// "ACT0", a spring between two bodies. See SecondaryActionParam.
struct ScdForce : ScdChunk {
    unsigned int name[2];  // +0x08; both are needed
    int kind;              // +0x10, only 0 exists
    float lengths[7];      // +0x14, a point of each body and the length without force
    float strength;        // +0x30, GUESS: name
    float damping;         // +0x34, GUESS: name
    unsigned int flags;    // +0x38, bit 0: when shorter, bit 1: when longer (GUESS)
};
static_assert(sizeof(ScdForce) == 0x3c, "ScdForce");

}  // namespace Common
}  // namespace Game
}  // namespace XG
