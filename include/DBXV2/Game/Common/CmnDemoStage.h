#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "Job/Functor.h"
#include "XG/Singleton.h"

namespace XG {
class HavokWorld;
class MapObject;
class MapWorld;
namespace Eva {
class EmCamera;
class EmDrawContext;
}
namespace Game {
namespace Common {

// The drawn stage. GUESS: name; Battle's MainSystem owns the same object. Only
// its calls from CmnDemoStage are known, the names are the addresses.
class StageMap {
public:
    explicit StageMap(int stage);  // 0x140266490
    ~StageMap();        // 0x140266b40

    void Func66F00();   // 0x140266f00
    void Func67F60(Eva::EmDrawContext* context, Job::HandlePrefix* job);  // 0x140267f60
    void Func68090(Eva::EmDrawContext* context);  // 0x140268090
    void Func680C0(Eva::EmDrawContext* context);  // 0x1402680c0
    void Func681C0(Eva::EmDrawContext* context);  // 0x1402681c0
    void Func68450(Eva::EmDrawContext* context);  // 0x140268450
    void Func684B0(Eva::EmDrawContext* context);  // 0x1402684b0
    XG::MapObject* Func69890(int index);  // 0x140269890
    XG::MapWorld* Func699C0();            // 0x1402699c0 GUESS: the loaded map
    void Func6A030(Job::HandlePrefix* job);  // 0x14026a030
    void Release();     // 0x14026b430

    unsigned char m_unk00[0x70];
    void* m_unk70;      // +0x70
    unsigned char m_unk78[0x8b0];
    int m_stage;        // +0x928
    unsigned char m_unk92c[0x4c4];
};
static_assert(sizeof(StageMap) == 0xdf0, "from its allocation");

// A map with its number in the list of the loaded maps, probably XG::MapWorld;
// Quest's QstMap has it at the same offset.
struct DemoMap {
    unsigned char m_unk00[0x18];
    int m_index;  // +0x18
};

// The settings of the stage. The cameras of the battle read the clip
// distances from m_camera. GUESS: names.
struct DemoStageCamera {
    unsigned char m_unk00[0x80];
    float m_near;  // +0x80
    float m_far;   // +0x84
    float m_fov;   // +0x88
};
struct DemoStageSettings {
    unsigned char m_unk00[0xfc];
    DemoStageCamera m_camera;  // +0xfc
};

// The stage behind the demo scenes. Its methods are the draw jobs of
// CmnDemoPlayer and the callbacks of its own loading jobs.
class CmnDemoStage : public Singleton<CmnDemoStage>, public Job::Helper {
public:
    CmnDemoStage();                         // 0x1402b4870
    virtual ~CmnDemoStage() { Release(); }  // deleting: 0x1402b49a0

    // GUESS: names. Each forwards to the map when there is one.
    void Func4A20();                        // 0x1402b4a20
    void Func4B30(Eva::EmDrawContext* context, Job::HandlePrefix* job);  // 0x1402b4b30
    void Func4B50(Eva::EmDrawContext* context);  // 0x1402b4b50
    void Func4B70(Eva::EmDrawContext* context);  // 0x1402b4b70
    void Func4B90(Eva::EmDrawContext* context);  // 0x1402b4b90
    void Func4BB0(Eva::EmDrawContext* context);  // 0x1402b4bb0
    void Func4BD0(Eva::EmDrawContext* context);  // 0x1402b4bd0
    void Release();                         // 0x1402b4bf0
    void* GetUnknown4CF0();                 // 0x1402b4cf0
    XG::MapWorld* GetWorld();               // 0x1402b4d10
    const void* GetCameraSettings() const;  // 0x1402b4d20
    // Loads the stage. In a battle the stage of the battle is used.
    void Load(int stage);                   // 0x1402b4d30
    void HideGates();                       // 0x1402b51a0
    int sub_1402b53c0();                    // folded; GUESS: whether it is loaded
    void Func53D0(Job::HandlePrefix* job);  // 0x1402b53d0
    void SetupCamera(Eva::EmCamera* camera);  // 0x1402b54a0
    void sub_14001f580();                   // folded, empty

private:
    typedef void (CmnDemoStage::*JobCallback)(Job::HandlePrefix* job);
    enum LoadState { STATE_NONE, STATE_BATTLE = 2 };  // of the battle: not ours to release
    enum File { FILE_1 = 1, FILE_EVENT = 2, FILE_SPM = 3, FILE_NUM };

    Job::HandlePrefix* RegisterJob(int section, JobCallback callback, void* owner);  // 0x1402b4a40
    void CancelLoadJob();                   // 0x1402b54f0
    void sub_1402b5600(Job::HandlePrefix* job);  // the loading job, not written

    int m_stage;                            // +0x020 -1: none
    int m_unk24;                            // +0x024
    XG::MapWorld* m_world;                  // +0x028
    DemoStageSettings m_settings;           // +0x030
    DemoMap* m_map;                         // +0x1b8
    StageMap* m_stage_map;                  // +0x1c0
    int m_state;                            // +0x1c8 LoadState
    Battle::CharacterFileTable m_files;     // +0x1d0
    Job::HandlePrefix* m_load_job;          // +0x1f0
    XG::HavokWorld* m_physics;              // +0x1f8
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
