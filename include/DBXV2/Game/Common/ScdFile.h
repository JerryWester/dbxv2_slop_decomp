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
    float unknown08;
    float unknown0c;
};

// The shape of a body.
//   kind 1: size[0..2]
//   kind 2: size[0]
//   kind 3 and 4: size[0..6]
struct ScdShape {
    int kind;
    float offset[3];    // length
    float rotation[3];  // not scaled
    float size[7];      // length
};
struct ScdShapeRadius {
    int kind;
    float radius;  // not scaled; ScdShape stands for 0.05
    float offset[3];
    float rotation[3];
    float size[7];
};

// Flags of a body.
enum {
    SCD_BODY_UNKNOWN3 = 3,  // to SecondaryBody +0x1a0
    SCD_BODY_UNKNOWN4 = 4,  // to SecondaryBody +0x184
};

// Bodies of version 1. Each kind adds fields to the one before. The mass is
// multiplied by the third power of the scale. `motion`: 4 and 5 stand for the
// kinds 1 and 0 of SecondaryBodyParam, all others for 2.

// "BDY0"
struct ScdBody1_0 : ScdChunk {
    unsigned int name;
    float axis[3];   // +0x0c, the limits of the turn are -180 and 180 degrees
    ScdShape shape;  // +0x18
    int motion;      // +0x50
    int unknown54;
    float mass;  // +0x58
    float unknown5c;
    float unknown60;
    float unread64;
    float unknown68;
    float unknown6c;
    float unknown70;
    float unknown74[3];  // length
    float unknown80;
    float unknown84;
    float unknown88;
};
static_assert(sizeof(ScdBody1_0) == 0x8c, "ScdBody1_0");

// "BDY1"
struct ScdBody1_1 : ScdChunk {
    unsigned int name;
    float axis[3];   // +0x0c
    ScdShape shape;  // +0x18
    int motion;      // +0x50
    int unknown54;
    float mass;  // +0x58
    float unknown5c;
    float unknown60;
    float unread64;
    float unknown68;
    float unknown6c;
    float unknown70;
    float unknown74;     // new
    float unknown78[3];  // length
    float unknown84;
    float unknown88;
    float unknown8c;
};
static_assert(sizeof(ScdBody1_1) == 0x90, "ScdBody1_1");

// "BDY2"
struct ScdBody1_2 : ScdChunk {
    unsigned int name;
    unsigned int flags;  // +0x0c, new
    float axis[3];       // +0x10
    ScdShape shape;      // +0x1c
    int motion;          // +0x54
    int unknown58;
    float mass;  // +0x5c
    float unknown60;
    float unknown64;
    float unread68;
    float unknown6c;
    float unknown70;
    float unknown74;
    float unknown78;
    float unknown7c[3];  // length
    float unknown88;
    float unknown8c;
    float unknown90;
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
    int unknown60;
    float mass;  // +0x64
    float unknown68;
    float unknown6c;
    float unread70;
    float unknown74;
    float unknown78;
    float unknown7c;
    float unknown80;
    float unknown84[3];  // length
    float unknown90;
    float unknown94;
    float unknown98;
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
    int unknown64;
    float mass;  // +0x68
    float unknown6c;
    float unknown70;
    float unread74;
    float unknown78;
    float unknown7c;
    float unknown80;
    float unknown84;
    float unknown88;     // new
    float unknown8c[3];  // length
    float unknown98;
    float unknown9c;
    float unknowna0;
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
    int unknown70;
    float mass;  // +0x74
    float unknown78;
    float unknown7c;
    float unread80;
    float unknown84;
    float unknown88;
    float unknown8c;
    float unknown90;
    float unknown94;
    float unknown98[3];  // length
    float unknowna4;
    float unknowna8;
    float unknownac;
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
    int unknown70;
    int unknown74;
    float mass;          // +0x78
    float unknown7c[4];
    float unknown8c;
    float unknown90[4];
    float unknowna0[3];  // length
    float unknownac;
    float unknownb0;
    float unknownb4;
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
    float unknown2c;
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
    float unknown64;  // kind 3 and 6
    float unknown68;  // kind 3 and 6
    float unknown6c;  // kind 6
    float unknown70;  // kind 6
    float unknown74;  // kind 6
};
static_assert(sizeof(ScdJoint0) == 0x78, "ScdJoint0");

// "SCR1"
struct ScdJoint1 : ScdJoint {
    float unknown64[4];  // kind 3; kind 6 as well
    float unknown74;     // the rest: kind 6
    float unknown78;
    float unknown7c;
    int unknown80;
};
static_assert(sizeof(ScdJoint1) == 0x84, "ScdJoint1");

// "SCR2"
struct ScdJoint2 : ScdJoint {
    float unknown64[4];  // kind 3; kind 6 as well
    float unknown74;     // kind 6
    float unknown78;     // kind 6
    float unknown7c;     // kind 6
    int unknown80;       // kind 6
    int unknown84;       // kind 3 and 6
    float unknown88[4];  // kind 3 and 6
    float unknown98;     // kind 6
    float unknown9c;     // kind 6
};
static_assert(sizeof(ScdJoint2) == 0xa0, "ScdJoint2");

// "ACT0", a force between two bodies.
struct ScdForce : ScdChunk {
    unsigned int name[2];  // +0x08; both are needed
    int kind;              // +0x10, only 0 exists
    float unknown14[7];    // length
    float unknown30;
    float unknown34;
    unsigned int flags;  // +0x38, two bits
};
static_assert(sizeof(ScdForce) == 0x3c, "ScdForce");

}  // namespace Common
}  // namespace Game
}  // namespace XG
