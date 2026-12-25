#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include "Eva/EmMath.h"
#include "Game/Lobby/CUniValue.h"
#include "Game/MatchingLobby/CMap.h"
#include "Job/Helper.h"

namespace XG {
namespace Eva {
class EmDrawContext;
class EmTextureContainer;
}
class MapObject;
class MapWorld;

namespace Game {
namespace Lobby {

// GUESS: element type. Only the 8-byte element size is known.
struct CMapEntry140;

// The bases are those of RTTI, the job list at +0x08.
class CMap : public CSingleton<CMap>, public Job::Helper {
public:
    typedef std::unordered_map<std::string, CUniValue> Values;
    typedef void (CMap::*JobCallback)(Job::HandlePrefix* job);

    CMap();
    virtual ~CMap();

    // GUESS: all names below. A map id is -1 for none.
    void sub_1403f5ed0(Job::HandlePrefix* job);   // 0x1403f5ed0, not reviewed
    void PrepareDrawJob(Job::HandlePrefix* job);  // 0x1403f6240
    void DrawEffectJob(Job::HandlePrefix* job);   // 0x1403f63e0
    void QueueObjects();                          // 0x1403f5ed0, what is drawn after the map itself
    void DrawOverlayObjects(Eva::EmDrawContext* context);  // 0x1403f62c0

    // Asked by CMapAdaptor only. GUESS: types.
    void sub_14001f580(void* arg);             // 0x14001f580 (folded) does nothing
    Values::iterator GetFirstValue();          // 0x1403f6cf0
    Values::iterator GetEndOfValues();         // 0x1403f6d10
    CUniValue* FindValue(const std::string& name);  // 0x1403f6d20
    int sub_1403f72e0(int arg);                // 0x1403f72e0
    int sub_1403f7310(void* arg1, void* arg2);  // 0x1403f7310 uses a Havok hit collector
    int sub_1403f7690(int arg);                // 0x1403f7690
    int sub_1403f76b0(int arg);                // 0x1403f76b0
    int IsValueSet(const char* name);          // 0x1403f7820
    int IsValueZero(const char* name);         // 0x1403f7900, 0 for an unknown one, too
    int HaveSameArea(int id1, int id2);        // 0x1403f7a00
    int CastRay(const Eva::EmVector* start, const Eva::EmVector* end, int layer, Eva::EmVector* normal, void* arg5, void* arg6);  // 0x1403f87d0

    int GetMapId() const;                      // 0x1403f6e70
    MapWorld* GetBaseMap() const;              // 0x1403f6e80
    MapWorld* GetMap() const;                  // 0x1403f6eb0
    MapWorld* GetMapOf(int id) const {
        if (id == -1) return nullptr;
        return id == 0 ? m_maps[0] : m_maps[id];
    }
    // The body of GetLayer; the game also has it in place in other members.
    MapWorld* FindLayer(int id) const {
        switch (id) {
            case -1:
            case 0:
                return nullptr;
        }
        return m_layers[id];
    }
    int GetMapNumber() const;                  // 0x1403f6ed0, 1 for the first map
    int GetUnk370() const;                     // 0x1403f6ef0
    int GetRoomIndex() const;                  // 0x1403f6f00
    const std::string& GetUnk350() const;      // 0x1403f6f30
    MapWorld* GetExtraMap(int index) const;    // 0x1403f6f40
    MapWorld* GetLayer(int id) const;          // 0x1403f6f50
    void* GetUnk3b0() const;                   // 0x1403f6f70
    // Reads a camera object of the map: its place, its target and the angle of view.
    int GetCamera(const int& id, const char* name, Eva::EmVector* position, Eva::EmVector* target, float* fov,
                  int use_id) const;  // 0x1403f6fe0
    // The place of an object and its turn around the vertical axis.
    int GetPlace(const int& id, const char* name, Eva::EmVector* position, float* angle, int use_id) const;  // 0x1403f71b0
    int GetAreaKind(int id);      // 0x1403f6f80, asks CResource
    int AreLayersLoaded();        // 0x1403f76d0
    int AreMapsLoaded();          // 0x1403f7720
    int GetUnk374() const;        // 0x1403f7300
    int IsUnk374InRange() const;  // 0x1403f76c0
    int IsOutdoor(int id) const;  // 0x1403f79e0
    int IsReady() const;          // 0x1403f7ae0

    void DrawObjectJob(Job::HandlePrefix* job);      // 0x1403f7af0
    void DrawObjectListJob(Job::HandlePrefix* job);  // 0x1403f7c10
    void DrawSubScene16Job(Job::HandlePrefix* job);  // 0x1403f7da0
    void DrawSubScene17Job(Job::HandlePrefix* job);  // 0x1403f8210
    void DrawModelJob(Job::HandlePrefix* job);       // 0x1403f7f00
    void DrawModelListJob(Job::HandlePrefix* job);   // 0x1403f8090
    void UpdateObjectJob(Job::HandlePrefix* job);    // 0x1403f83d0
    void UpdateStepObjectJob(Job::HandlePrefix* job);  // 0x1403f85e0
    void DestroyLayers();                            // 0x1403f8b40
    void ReleaseLayerPhysics();                      // 0x1403f8f00

    static void RequestUnk1588788();                  // 0x1403f8f50
    void SetUnk1a0(int value);                        // 0x1403f8f60
    void SetUnk1d8(void* value);                      // 0x1403f8f70
    MapObject* FindListObject(const int& id, const char* name, int index) const;  // 0x1403f8f80
    void SetUnk370(int value);                        // 0x1403f8fe0
    void SetUnk470(int value);                        // 0x1403f8ff0
    void SetUnk374(int value, const std::string& name);  // 0x1403f9000
    void SortMaps();                                  // 0x1403f9030
    void DetachJobs();                                // 0x1403fd480
    Eva::EmTextureContainer* GetEnvMap() const { return m_env_map; }  // GUESS: name

private:
    void sub_1403f5df0(Job::HandlePrefix* job);  // ends a job that has nothing to draw
    void sub_1403fa320(Job::HandlePrefix* job);
    void sub_1403fa5c0(Job::HandlePrefix* job);
    static void sub_1403fd5b0(Eva::EmDrawContext* context, void* args);
    static void sub_1403fd7f0(Eva::EmDrawContext* context, void* args);
    static void sub_1403fd9c0(Eva::EmDrawContext* context, void* args);

    void Finalize();  // sub_1403f57a0
    void Setup();     // sub_1403fca00

    MapWorld* m_maps[16];                             // +0x020, by map id
    MapWorld* m_layers[17];                           // +0x0a0, by map id; the first is not used
    MapWorld* m_extra_maps[2];                        // +0x128
    void* m_unk138;                                   // +0x138
    std::vector<CMapEntry140*> m_vec140;              // +0x140
    std::vector<MapObject*> m_vec158;                  // +0x158
    std::vector<MapObject*> m_vec170;                  // +0x170
    std::vector<MapObject*> m_vec188;                  // +0x188
    int m_unk1a0;                                     // +0x1a0
    std::vector<MapObject*> m_vec1a8;                  // +0x1a8
    std::vector<MapObject*> m_vec1c0;                  // +0x1c0
    void* m_unk1d8;                                   // +0x1d8
    unsigned char m_pad1e0[0x08];                     // +0x1e0
    std::vector<CMapEntry140*> m_vec1e8;              // +0x1e8
    unsigned char m_unk200[0xfc];                     // +0x200..+0x2fb
    int m_step;                                       // +0x2fc, 6 when the map is ready
    unsigned char m_pad300[0x08];                     // +0x300
    Values m_values;                                  // +0x308 (0x40B)
    int m_map_id;                                     // +0x348
    int m_unk34c;                                     // +0x34c
    std::string m_str350;                             // +0x350
    int m_unk370;                                     // +0x370
    int m_unk374;                                     // +0x374
    std::string m_str378;                             // +0x378
    Eva::EmTextureContainer* m_env_map;               // +0x398, given to the scene by CControl
    unsigned char m_pad3a0[0x08];                     // +0x3a0
    unsigned int m_draw_flags;                                 // +0x3a8
    void* m_unk3b0;                                   // +0x3b0
    Job::HandlePrefix* m_unk3b8;                      // +0x3b8
    Job::HandlePrefix* m_unk3c0;                      // +0x3c0
    Job::HandlePrefix* m_unk3c8;                      // +0x3c8
    Job::HandlePrefix* m_unk3d0;                      // +0x3d0
    std::vector<Job::HandlePrefix*> m_jobs;           // +0x3d8
    MatchingLobby::MMapOwnedObj* m_unk3f0;            // +0x3f0
    MatchingLobby::MMapOwnedObj* m_unk3f8;            // +0x3f8
    MatchingLobby::MMapOwnedObj* m_unk400;            // +0x400
    MatchingLobby::MMapOwnedObj* m_unk408;            // +0x408
    MatchingLobby::MMapOwnedObj* m_unk410;            // +0x410
    XG::Monitor m_monitor;                            // +0x418..+0x43f
    void* m_unk440;                                   // +0x440
    int m_unk448;                                     // +0x448
    float m_unk44c;                                   // +0x44c
    MatchingLobby::MMapSub3FE2E0 m_sub450;            // +0x450
    int m_unk470;                                     // +0x470
};
static_assert(sizeof(CMap) == 0x478, "CMap size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
