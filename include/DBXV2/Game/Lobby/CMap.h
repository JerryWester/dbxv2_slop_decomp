#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include "Eva/EmMath.h"
#include "Game/MatchingLobby/CMap.h"
#include "Job/Helper.h"

namespace XG {
namespace Eva { class EmDrawContext; }
class MapObject;
class MapWorld;

namespace Game {
namespace Lobby {

// Hash-map value (0x30 bytes): vtable dat_1410837e0, one word, a string.
class CUniValue {
public:
    virtual ~CUniValue();
    void* m_unk08;      // +0x08
    std::string m_str;  // +0x10
};

// GUESS: element types. Only the 8-byte element size is known.
struct CMapEntry140;
struct CMapEntry158;

// The listener list is a second, non-polymorphic base at +0x08: the
// constructor stores the CMap vtable only after building it.
class CMap : public CSingleton<CMap>, public ao::CSysMsgListenerList {
public:
    CMap();
    virtual ~CMap();

    // GUESS: all names below. A map id is -1 for none.
    void PrepareDrawJob(Job::HandlePrefix* job);  // 0x1403f6240
    void DrawEffectJob(Job::HandlePrefix* job);   // 0x1403f63e0

    // Asked by CMapAdaptor only. GUESS: types.
    void sub_14001f580(void* arg);             // 0x14001f580 (folded) does nothing
    Eva::EmVector sub_1403f6cf0();             // 0x1403f6cf0
    Eva::EmVector sub_1403f6d10();             // 0x1403f6d10
    int sub_1403f6d20(const char* name);       // 0x1403f6d20
    int sub_1403f72e0(int arg);                // 0x1403f72e0
    int sub_1403f7310(void* arg1, void* arg2);  // 0x1403f7310 uses a Havok hit collector
    int sub_1403f7690(int arg);                // 0x1403f7690
    int sub_1403f76b0(int arg);                // 0x1403f76b0
    int sub_1403f7820(const char* name);       // 0x1403f7820
    int sub_1403f7a00(int arg1, int arg2);     // 0x1403f7a00 asks CResource
    int CastRay(const Eva::EmVector* start, const Eva::EmVector* end, int layer, Eva::EmVector* normal, void* arg5, void* arg6);  // 0x1403f87d0

    int GetMapId() const;                      // 0x1403f6e70
    MapWorld* GetBaseMap() const;              // 0x1403f6e80
    MapWorld* GetMap() const;                  // 0x1403f6eb0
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
    int GetUnk374() const;        // 0x1403f7300
    int IsUnk374InRange() const;  // 0x1403f76c0
    int IsOutdoor(int id) const;  // 0x1403f79e0
    int IsReady() const;          // 0x1403f7ae0

    void DrawObjectJob(Job::HandlePrefix* job);      // 0x1403f7af0
    void DrawObjectListJob(Job::HandlePrefix* job);  // 0x1403f7c10
    void DrawSubScene16Job(Job::HandlePrefix* job);  // 0x1403f7da0
    void DrawSubScene17Job(Job::HandlePrefix* job);  // 0x1403f8210
    void DestroyLayers();                            // 0x1403f8b40

    static void RequestUnk1588788();                  // 0x1403f8f50
    void SetUnk1a0(int value);                        // 0x1403f8f60
    void SetUnk1d8(void* value);                      // 0x1403f8f70
    MapObject* FindListObject(const int& id, const char* name, int index) const;  // 0x1403f8f80
    void SetUnk370(int value);                        // 0x1403f8fe0
    void SetUnk470(int value);                        // 0x1403f8ff0
    void SetUnk374(int value, const std::string& name);  // 0x1403f9000
    void SortMaps();                                  // 0x1403f9030
    void DetachJobs();                                // 0x1403fd480

private:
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
    std::vector<CMapEntry158*> m_vec158;              // +0x158
    std::vector<CMapEntry158*> m_vec170;              // +0x170
    std::vector<CMapEntry158*> m_vec188;              // +0x188
    int m_unk1a0;                                     // +0x1a0
    std::vector<CMapEntry158*> m_vec1a8;              // +0x1a8
    std::vector<CMapEntry158*> m_vec1c0;              // +0x1c0
    void* m_unk1d8;                                   // +0x1d8
    unsigned char m_pad1e0[0x08];                     // +0x1e0
    std::vector<CMapEntry140*> m_vec1e8;              // +0x1e8
    unsigned char m_unk200[0xfc];                     // +0x200..+0x2fb
    int m_step;                                       // +0x2fc, 6 when the map is ready
    unsigned char m_pad300[0x08];                     // +0x300
    std::unordered_map<std::string, CUniValue> m_values;  // +0x308 (0x40B)
    int m_map_id;                                     // +0x348
    int m_unk34c;                                     // +0x34c
    std::string m_str350;                             // +0x350
    int m_unk370;                                     // +0x370
    int m_unk374;                                     // +0x374
    std::string m_str378;                             // +0x378
    unsigned char m_pad398[0x10];                     // +0x398
    unsigned int m_draw_flags;                                 // +0x3a8
    void* m_unk3b0;                                   // +0x3b0
    ao::SysMsgListener* m_unk3b8;                     // +0x3b8
    ao::SysMsgListener* m_unk3c0;                     // +0x3c0
    ao::SysMsgListener* m_unk3c8;                     // +0x3c8
    ao::SysMsgListener* m_unk3d0;                     // +0x3d0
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
