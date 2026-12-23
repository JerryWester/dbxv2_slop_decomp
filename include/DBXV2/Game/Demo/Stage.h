#pragma once
#include <vector>
#include "Job/Helper.h"
#include "XG/HavokWorld.h"
#include "XG/MapFile.h"
#include "XG/MapWorld.h"
#include "XG/Monitor.h"

namespace XG {
class MapLightUpdate;
class MapObject;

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

    int sub_1401131a0() const;                // (folded) the counterpart of the next
    void sub_140385160(int value);            // not written, 0 for a movie over the whole screen
    void sub_140365150(int value);            // (folded) a setter
    void sub_14017d4c0(int value);            // (folded) a setter
    int GetStage();                          // 0x140383fc0, -1 for none
    void* GetUnknown4030();                  // 0x140384030
    static MapWorld* GetActiveWorld();       // 0x1403840a0, the map outside of the cutscene
    static MapPhysicsWorld* GetPhysics();    // 0x140384150, of that map
    // Starts an effect at a place; `object` becomes its owner.
    void PlayEffect(int type, int id, const Eva::EmVector* position, const Eva::EmVector* direction, MapObject* object,
                    int arg);  // 0x140386ee0
    void AddLink(int source, int node, int target) {
        if (m_links.size() < 16) {
            Link link = {source, node, target};
            m_links.push_back(link);
        }
    }
    void SetupLobby(MapWorld* world);        // 0x140385250

    void SelectArea(int index, int force);  // 0x140382ab0, -1 for the map outside
    void UpdateGlare();                     // 0x140385450. GUESS: name
    void EnableObject(const char* name, int enable);  // 0x140385170, its collision
    void EnableShip(int enable);                      // 0x140385280, the same for one object

    // The steps of a frame. They fill the sections of the job manager.
    void QueueUpdateWorld(int section);  // 0x140384ca0
    void QueueAreaJobs(int section);     // 0x1403846d0
    void UpdateAreaObjects();            // 0x140384eb0
    void UpdateWorld(float delta);       // 0x140385390
    void UpdatePhysics(float delta);     // 0x140385540
    void StepWorld(float delta);         // 0x1403855a0
    void QueueUpdate(float delta);       // 0x140385620
    void QueueDraw();                    // 0x140382df0
    void QueueDraw16();                  // 0x140383290, sub scene 16
    void QueueDrawModels();              // 0x140383500
    void Draw7(Eva::EmDrawContext* context);  // 0x14001f580, folded: does nothing
    void QueueDraw18();                  // 0x140383900, sub scene 18

    void SetupShadow();            // 0x140382a40
    void CollectShadow(void* arg);  // 0x140383220
    void SortAll();                // 0x140385340

    // Jobs.
    void RunArea(Job::HandlePrefix* job);      // 0x140384460
    void UpdateWorld(Job::HandlePrefix* job);  // 0x140384490
    void UpdateLinks(Job::HandlePrefix* job);  // 0x140384550
    void DrawListJob(Job::HandlePrefix* job);        // 0x1403859c0
    void DrawModelListJob(Job::HandlePrefix* job);   // 0x140385b90
    void DrawObjectJob(Job::HandlePrefix* job);      // 0x140385db0
    void DrawSubScene16Job(Job::HandlePrefix* job);  // 0x140385ef0
    void DrawModelJob(Job::HandlePrefix* job);       // 0x140385fa0
    void DrawSubScene18Job(Job::HandlePrefix* job);  // 0x140386160

private:
    // One map with what belongs to it.
    struct Area {
        Area();          // 0x140382620
        void Release();  // 0x140384d20

        HavokWorld* m_physics00;
        MapWorld* m_world08;
        MapFile* m_file10;
        MapLightUpdate* m_light18;  // changes the lights of the map
        Battle::CharacterFileHandle* m_shader20;
        int m_stage28;
        void* m_unknown30;
        // The entries are used as MapObject*. The destructor of these lists (0x14003e8b0) is not
        // the one of MapWorld::DrawLists (0x140070770), so the element type differs and stays open.
        std::vector<void*> m_objects38;
        std::vector<void*> m_objects50;
        std::vector<void*> m_objects68;
        std::vector<void*> m_objects80;
        unsigned int m_lighting98;  // slot of the resource manager
    };
    static_assert(sizeof(Area) == 0xa0, "stride of the areas");

    // An object that follows a node of another one.
    struct Link {
        int m_source;
        int m_node;
        int m_target;
    };
    // Lends a map object to an effect as its owner (an IVfxOwner, by its use).
    // Built and destroyed by functions of the battle's stage.
    struct Slot {
        Slot();   // 0x140273fe0, called only
        ~Slot();  // 0x140274000, called only
        void* GetObject() const;           // 0x140098f00 (folded)
        void SetObject(MapObject* object);  // 0x140274490
        unsigned char m_unknown00[0x10];
    };

    static const unsigned int kAreas = 4;

    Slot* FindFreeSlot() {
        for (int i = 0; i < 128; ++i) {
            if (!m_slots[i].GetObject()) return &m_slots[i];
        }
        return nullptr;
    }
    MapWorld* GetWorld() {
        if (m_area2c < 0) return GetActiveWorld();
        if (static_cast<unsigned int>(m_area2c) < kAreas) return m_areas[m_area2c].m_world08;
        return nullptr;
    }

    MapPhysicsWorld* GetCurrentPhysics() {
        MapWorld* world = GetWorld();
        return world ? world->GetPhysics() : nullptr;
    }
    Area& GetCurrentArea() { return m_area2c < 0 ? m_main : m_areas[m_area2c]; }

    Job::HandlePrefix* RegisterJob(Job::QueuePrefix* queue, Stage* receiver, JobCallback callback,
                                   void* owner);  // 0x140382500
    void LoadArea(Area* area, const char* name, int with_shader);  // 0x140386b20, not written
    void SetupArea(Area* area, MapWorld* world);                   // 0x140386210
    void CreateArea(Area* area);                                   // 0x1403866a0
    void PrepareArea(Area* area, int map);                        // 0x140385760
    // 0x14026a0a0 (folded), called only. GUESS: name
    int DrawObjectCallback(MapObjectModel* model, Eva::EmDrawContext* context, int flags, const MapDrawColor* color);
    void AnimateObject(MapObject* object);  // 0x1403850b0
    // Bodies that retail has both as a function and expanded in a caller.
    void ReleaseImpl();
    Job::HandlePrefix* RegisterJobImpl(Job::QueuePrefix* queue, Stage* receiver, JobCallback callback, void* owner);
    void UpdateGlareImpl();
    void UpdateWorldImpl(float delta);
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
