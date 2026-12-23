#pragma once
#include <vector>
#include "Job/Helper.h"
#include "XG/HavokWorld.h"
#include "XG/MapFile.h"
#include "XG/Monitor.h"

namespace XG {
class MapWorld;

namespace Game {
namespace Battle { class CharacterFileHandle; }
namespace Common { class SceneResourceManager; }
namespace Demo {
struct FileHeader;

// The map of a cutscene (name from the RTTI of its job functors, a member of
// the player). It either draws the map that is already there or one of up to
// four maps of its own. GUESS: member and method names.
class Stage : public Job::Helper {
public:
    typedef void (Stage::*JobCallback)(Job::HandlePrefix* job);

    Stage();   // 0x140382690
    ~Stage();  // 0x1403828b0

    void Load(const FileHeader* file);  // 0x1403845c0
    int IsReady();                      // 0x140384300
    void Setup();                       // 0x140384170
    void Release();                     // 0x140384df0

    int GetStage();                          // 0x140383fc0, -1 for none
    void* GetUnknown4030();                  // 0x140384030
    static MapWorld* GetActiveWorld();       // 0x1403840a0, the map outside of the cutscene
    static MapPhysicsWorld* GetPhysics();    // 0x140384150, of that map
    void SetupLobby(MapWorld* world);        // 0x140385250

    void SetupShadow();            // 0x140382a40
    void CollectShadow(void* arg);  // 0x140383220
    void SortAll();                // 0x140385340

    // Jobs.
    void RunArea(Job::HandlePrefix* job);      // 0x140384460
    void UpdateWorld(Job::HandlePrefix* job);  // 0x140384490
    void UpdateLinks(Job::HandlePrefix* job);  // 0x140384550

private:
    // One map with what belongs to it.
    struct Area {
        Area();          // 0x140382620
        void Release();  // 0x140384d20

        HavokWorld* m_physics00;
        MapWorld* m_world08;
        MapFile* m_file10;
        MapFile* m_file18;  // GUESS: type, only its first two slots are used
        Battle::CharacterFileHandle* m_shader20;
        int m_stage28;
        void* m_unknown30;
        std::vector<void*> m_unknown38;
        std::vector<void*> m_unknown50;
        std::vector<void*> m_unknown68;
        std::vector<void*> m_unknown80;
        unsigned int m_lighting98;  // slot of the resource manager
    };
    static_assert(sizeof(Area) == 0xa0, "stride of the areas");

    // An object that follows a node of another one.
    struct Link {
        int m_source;
        int m_node;
        int m_target;
    };
    // Built and destroyed by functions of the battle's stage.
    struct Slot {
        Slot();   // 0x140273fe0, called only
        ~Slot();  // 0x140274000, called only
        unsigned char m_unknown00[0x10];
    };

    static const unsigned int kAreas = 4;

    MapWorld* GetWorld() {
        if (m_area2c < 0) return GetActiveWorld();
        if (static_cast<unsigned int>(m_area2c) < kAreas) return m_areas[m_area2c].m_world08;
        return nullptr;
    }

    Job::HandlePrefix* RegisterJob(Job::QueuePrefix* queue, Stage* receiver, JobCallback callback,
                                   void* owner);  // 0x140382500
    void LoadArea(Area* area, const char* name, int with_shader);  // 0x140386b20, not written
    void SetupArea(Area* area, MapWorld* world);                   // 0x140386210, not written
    void CreateArea(Area* area);                                   // 0x1403866a0, not written
    void StepArea(Area* area, int channel);                        // 0x140385760, not written
    void RunAreaImpl(void* target);                                // 0x1403850b0, not written
    // Bodies that retail has both as a function and expanded in a caller.
    void ReleaseImpl();
    int GetStageImpl();
    void MoveLinks(float delta);                                   // 0x1403874a0

    int m_ready18;
    int m_unknown1c;  // set through the folded 0x140385160
    int m_unknown20;
    int m_unknown24;
    int m_unknown28;
    int m_area2c;  // -1: the map outside of the cutscene
    Area m_main;                    // +0x030
    Area m_areas[kAreas];           // +0x0d0
    Monitor m_monitor;              // +0x350
    std::vector<Link> m_links;      // +0x378
    Slot m_slots[128];              // +0x390
    int m_env_texture;              // +0xb90, of the scene before the cutscene
    Common::SceneResourceManager* m_resources;  // +0xb98, only without a battle
};
static_assert(sizeof(Stage) == 0xba0, "last member at +0xb98");
}  // namespace Demo
}  // namespace Game
}  // namespace XG
