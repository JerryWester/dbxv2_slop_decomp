#pragma once
#include <vector>
#include "Eva/EmMath.h"
#include "Game/Common/Procedure/Single.h"
#include "XG/NonCopyable.h"

namespace XG {
namespace Game {
namespace Common {

// The actions of the figures in a figure battle, one procedure per figure.
// Not an XG::Singleton: the instance is created on first use. Class names from
// the RTTI, the other names are guesses.
class TtlFigureAction : private NonCopyable<TtlFigureAction> {
public:
    struct Pair {
        Pair() : m_unk0(0), m_unk4(0) {}

        int m_unk0;
        int m_unk4;
    };

    // Constant values of the actions, built on first use. Only the values and
    // their types are known, not what they stand for.
    struct Table {
        // The values themselves (0x14158f460), shared by all users. Their implicit
        // constructor is 0x1408a0800.
        static const Table& Get() {
            static const Table s_table;
            return s_table;
        }

        Pair m_unk000[16];
        int m_unk080 = 10;
        int m_unk084 = 20;
        float m_unk088 = 0.2f;
        float m_unk08c = 0.8f;
        float m_unk090 = 0.1f;
        float m_unk094 = 0.5f;
        int m_unk098 = 0;
        int m_unk09c = 10000;
        int m_unk0a0 = 100;
        int m_unk0a4 = 99999;
        int m_unk0a8 = 1;
        int m_unk0ac = 2;
        int m_unk0b0 = 5;
        int m_unk0b4 = 7;
        int m_unk0b8 = 15;
        int m_unk0bc = 35;
        int m_unk0c0 = 25;
        int m_unk0c4 = -100;
        float m_unk0c8 = 0.1f;
        float m_unk0cc = 0.15f;
        float m_unk0d0 = 0.2f;
        float m_unk0d4 = 0.25f;
        float m_unk0d8 = 0.5f;
        int m_unk0dc = 500;
        int m_unk0e0 = 2000;
        float m_unk0e4 = 0.35f;
        int m_unk0e8 = 5;
        int m_unk0ec = 3;
        int m_unk0f0 = 10;
        int m_unk0f4 = 10;
        int m_unk0f8 = 10;
        int m_unk0fc = 5;
        int m_unk100 = 20;
        int m_unk104 = 10;
        int m_unk108 = 15;
        int m_unk10c = 5;
        float m_unk110 = 0.5f;
        int m_unk114 = 20;
        int m_unk118 = 5;
        int m_unk11c = 15;
        int m_unk120 = 5;
        int m_unk124 = 1;
        int m_unk128 = 8;
        int m_unk12c = 4;
        int m_unk130 = 3;
        int m_unk134 = 3;
        int m_unk138 = 4;
        int m_unk13c = 3;
        int m_unk140 = 2;
        int m_unk144 = 10;
        int m_unk148 = 10;
        int m_unk14c = 10;
        int m_unk150 = 0;
        int m_unk154 = 10;
        int m_unk158 = 0;
        int m_unk15c = 10;
        int m_unk160 = 10;
        int m_unk164 = 5;
        int m_unk168 = 20;
        int m_unk16c = 10;
        int m_unk170 = 20;
        int m_unk174 = 10;
        int m_unk178 = 10;
        int m_unk17c = 0;
        int m_unk180 = 20;
        int m_unk184 = 10;
        int m_unk188 = 20;
        int m_unk18c = 10;
        int m_unk190 = 5;
        int m_unk194 = 15;
        int m_unk198 = 5;
        int m_unk19c = 5;
        int m_unk1a0 = 0;
        int m_unk1a4 = 0;
        float m_unk1a8 = 2.0f;
        float m_unk1ac = 0.5f;
        float m_unk1b0 = 3.0f;
        int m_unk1b4 = 3000;
        float m_unk1b8 = 1.5f;
        float m_unk1bc = 1.3f;
        float m_unk1c0 = 1.3f;
        float m_unk1c4 = 1.3f;
        int m_unk1c8 = 1000;
        float m_unk1cc = 1.7f;
        float m_unk1d0 = 1.7f;
        int m_unk1d4 = 5000;
        int m_unk1d8 = 3000;
        int m_unk1dc = 3000;
        int m_unk1e0 = 3000;
        float m_unk1e4 = 2.5f;
        float m_unk1e8 = 2.0f;
        int m_unk1ec = 3000;
        int m_unk1f0 = 3000;
        int m_unk1f4 = 3000;
        int m_unk1f8 = 3000;
        int m_unk1fc = 3000;
        int m_unk200 = 3000;
        int m_unk204 = 3000;
        int m_unk208 = 3000;
        int m_unk20c = 3000;
        int m_unk210 = 3000;
        int m_unk214 = 3000;
        float m_unk218 = 1.3f;
        float m_unk21c = 1.3f;
        float m_unk220 = 1.3f;
        float m_unk224 = 1.3f;
        float m_unk228 = 2.0f;
        float m_unk22c = 2.0f;
        float m_unk230 = 1.5f;
        float m_unk234 = 1.5f;
        float m_unk238 = 1.5f;
        float m_unk23c = 1.5f;
        float m_unk240 = 1.0f;
        float m_unk244 = 0.5f;
        float m_unk248 = 0.04f;
        float m_unk24c = 0.04f;
        int m_unk250 = 1;
        int m_unk254 = 10;
        int m_unk258 = 60;
        float m_unk25c = 1.0f;
        int m_unk260 = 11;
        int m_unk264 = 5;
        int m_unk268 = 0;
        int m_unk26c = 3;
        float m_unk270 = 8.0f;
        float m_unk274 = 0.125f;
        int m_unk278 = 40;
        float m_unk27c = 0.75f;
        int m_unk280 = 5;
        int m_unk284 = 0;
        int m_unk288 = 3;
        float m_unk28c = 5.0f;
        float m_unk290 = 0.125f;
        int m_unk294 = 5;
        float m_unk298 = 2.5f;
        float m_unk29c = 0.0f;
        float m_unk2a0 = 0.0f;
        float m_unk2a4 = 0.25f;
        float m_unk2a8 = 0.333333f;
        float m_unk2ac = 0.5f;
        float m_unk2b0 = 1.0f;
        float m_unk2b4 = 1.0f;
        float m_unk2b8 = 1.0f;
        float m_unk2bc = 1.0f;
        float m_unk2c0 = 8.5f;
        float m_unk2c4 = 0.5f;
        float m_unk2c8 = 0.333333f;
        float m_unk2cc = 0.2f;
        int m_unk2d0 = 70;
        int m_unk2d4 = 150;
        int m_unk2d8 = 250;
        int m_unk2dc = 5;
        int m_unk2e0 = 10;
        int m_unk2e4 = 0;
        int m_unk2e8 = 10;
        int m_unk2ec = 60;
        float m_unk2f0 = 1.2f;
        int m_unk2f4 = 0;
        int m_unk2f8 = 10;
        int m_unk2fc = 20;
        int m_unk300 = 30;
        int m_unk304 = 50;
        int m_unk308 = 50;
        int m_unk30c = 50;
        int m_unk310 = 50;
        float m_unk314 = 1.5f;
        float m_unk318 = 0.175f;
        float m_unk31c = 0.0175f;
        float m_unk320 = 14.0f;
        int m_unk324 = 99;
        int m_unk328 = 50;
        int m_unk32c = 9;
    };

    // What a figure does.
    enum Kind { KIND_HOP = 1, KIND_LAND = 2, KIND_SHAKE = 3 };

    struct Param {
        Param() : m_kind(0), m_frames(0) {}

        int m_kind;             // Kind, any other value ends the action
        unsigned int m_frames;  // 0: the usual time of the kind
    };

    class SingleProc : public Procedure::Single<SingleProc> {
    public:
        // Curves of Ease.
        enum Curve {
            CURVE_IN_BACK = 1,
            CURVE_OUT_BACK = 2,
            CURVE_IN_OUT_BACK = 3,
            CURVE_IN_BOUNCE = 4,
            CURVE_OUT_BOUNCE = 5,
            CURVE_IN_OUT_BOUNCE = 6,
            CURVE_IN_EXPO = 7,
            CURVE_OUT_EXPO = 8,
            CURVE_IN_OUT_EXPO = 9,
            CURVE_IN_QUINT = 10,
            CURVE_OUT_QUINT = 11,
            CURVE_IN_OUT_QUINT = 12
        };

        SingleProc()
            : m_active(0),
              m_figure(-1),
              m_position(Eva::EmMathConst::vZero),
              m_rotation(Eva::EmMathConst::vZero),
              m_landed(0) {}

        void Start(const Param& param);
        int IsActive() const { return m_active; }

        // Easing that bounces three times before it rests at 1.
        float EaseOutBounce(float t);  // 0x1408a1330
        static const Table& GetTable();  // 0x1408a13c0

        int m_active;              // +0x48
        int m_figure;              // +0x4c index of the battle character, -1: none
        Param m_param;             // +0x50
        Eva::EmVector m_position;  // +0x60 added to the position of the action
        Eva::EmVector m_rotation;  // +0x70 added to its rotation
        int m_landed;              // +0x80 the update in which it touched the ground

    private:
        // Puts the figure at an offset from its place, with a rotation.
        void Apply(const Eva::EmVector& position, const Eva::EmVector& rotation);  // 0x1408a1000
        // How far a movement is after some of its updates.
        float Ease(unsigned int frame, unsigned int frames, int curve);  // 0x1408a21d0

        void StateLand();     // 0x1408a1570
        void StateEnd();      // 0x1408a17d0
        void StateHopUp();    // 0x1408a1820
        void StateHopDown();  // 0x1408a1960
        void StateShake();    // 0x1408a1bd0
        void StateReset();    // 0x1408a1ce0
    };

    TtlFigureAction() {}
    virtual ~TtlFigureAction() {}  // deleting: 0x1408a0fb0

    static void Create();                    // 0x1408a1290
    static void Destroy();                   // 0x1408a1300
    static TtlFigureAction* GetInstance();   // 0x1408a1430
    void Setup();                            // 0x1408a1490
    void Play(int figure, const Param& param);  // 0x1408a1fb0
    void Play(int figure, int kind);         // 0x1408a21b0
    void Update();                           // 0x1408a2560

private:
    static TtlFigureAction* s_instance;  // 0x14158f430

    std::vector<SingleProc> m_procs;  // +0x08
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
