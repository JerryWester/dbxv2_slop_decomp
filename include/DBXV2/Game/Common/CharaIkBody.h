#pragma once
#include "Eva/EmMath.h"
#include "XG/IkCharacter.h"

namespace XG {
class IkBone;

namespace Game {
namespace Common {

class IChara;

// Keeps the feet of a character on the ground with an XG::IkCharacter: casts a
// ray per foot, moves the body up or down and bends the legs. The class has no
// RTTI. GUESS: all names.
class CharaIkBody {
public:
    explicit CharaIkBody(IChara* chara);   // 0x14029f1f0
    ~CharaIkBody();                        // 0x14029f5d0
    void ResetHeight();                    // 0x14029f650
    void MeasureFeet();                    // 0x14029f690
    void Apply(void* unused);              // 0x14029f990
    void UseCollision1E();                 // 0x1402a0280
    void SetFootFree(int foot, int free);  // 0x1402a02a0

    enum { FOOT_NUM = 2, FOOT_MAX = 6 };

    enum { NAME_ROOT, NAME_MIDDLE, NAME_END, NAME_TOE, NAME_NUM };

    int m_ready00;                       // the legs of m_ik are there
    int m_disabled04;                    // +0x004 not 0: the feet are left as they are
    IChara* m_chara08;
    int m_free_feet10;                   // +0x010 two bits per foot that is not put on the ground
    float m_size14;                      // +0x014 of the character
    Eva::EmMatrix m_world20;
    char m_names60[FOOT_NUM][NAME_NUM][0x10];  // of the nodes, empty: none
    int m_kinds_e0[FOOT_NUM];            // +0x0e0 of the bones, 0: a leg with toes
    int m_foot_num_e8;
    float m_end_offsets_ec[FOOT_NUM];    // +0x0ec height of the ankles over the ground
    float m_toe_offsets_f4[FOOT_NUM];    // +0x0f4 and of the toes
    IkCharacter m_ik100;
    float m_unk1b0;                      // +0x1b0 to +0x1cc: from the CharaCostumeRow
    float m_max_offset1b4;
    float m_cast_up1b8;
    float m_cast_down1bc;
    float m_step_limit1c0;
    float m_end_offset1c4;
    float m_toe_offset1c8;
    float m_unk1cc;
    int m_slots1d0[FOOT_NUM];            // +0x1d0 of the bones in m_ik, -1: none
    unsigned int m_given_feet1d8;        // +0x1d8 a bit per foot that stands, for one frame
    int m_use_given1dc;                  // +0x1dc not 0: m_given_feet1d8 decides
    Eva::EmVector m_base1e0;             // +0x1e0 where b_C_Base is
    Eva::EmVector m_feet1f0[FOOT_NUM];   // +0x1f0 the soles, relative to it
    Eva::EmVector m_follow210;           // +0x210 follows the base at the distance below
    float m_follow_distance220;
    int m_unk224;
    int m_unk228;                        // +0x228 goes round the feet
    int m_ground_frames22c[FOOT_NUM];    // +0x22c frames a lifted foot still counts as standing
    float m_height234;                   // +0x234 of the body, smoothed
    float m_unk238;
    float m_unk23c;
    float m_unk240;
    float m_unk244;
    float m_offset248;                   // +0x248 moves the whole character
    int m_has_toes24c;
    int m_unk250;
    int m_restart254;                    // +0x254 set when the character was placed somewhere
    int m_move_body258;                  // +0x258 moves the character as well as its legs
    int m_collision25c;                  // +0x25c what the rays hit

private:
    int CreateBones();                   // 0x1402a0300
    // The place of a node in the pose without the changes of this class.
    static void GetNodePosition(IChara* chara, int node, Eva::EmVector* out);  // 0x1402a05f0
    // Expanded wherever they are used.
    void SetName(int foot, int name, const char* text);
    const char* GetName(int foot, int name) const;
    const char* GetFootName(int foot) const;
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
