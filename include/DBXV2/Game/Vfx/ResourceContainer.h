#pragma once
#include <string>
#include <vector>
#include "Eva/EmMotion.h"
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/TextureResource.h"

namespace XG {
namespace Eva {
class EmMaterialContainer;
class EmObject;
class EmTextureContainer;
struct ColorFadeEffectDescription;
}
namespace Game {
namespace Vfx {

struct SpawnEntry;

struct ObjectResource {
    ObjectResource();
    ~ObjectResource();
    void Init();
    void Update();
    int IsReady() const;
    void Request(const char* path, int type);
    void Release();

    Eva::EmObject* m_object;               // 0x00
    Eva::EmMaterialContainer* m_material;  // 0x08
    Eva::EmTextureContainer* m_texture;    // 0x10
    Eva::EmMotion* m_motions[2];           // 0x18..0x28
    Battle::CharacterFileHandle* m_files[5];  // 0x28..0x50
    Common::TextureResource m_tex_resource;   // 0x50..0x98
};

struct LightMotionResource {
    void Request(const char* path);  // folded with ColorFadeResource::Request
    ~LightMotionResource();
    Eva::EmResult Create(const Eva::EMA_HEADER* header);
    void Release();

    Eva::EmMotion* m_motion;               // 0x00
    Battle::CharacterFileHandle* m_file;   // 0x08
};

struct ParticleResource {
    ~ParticleResource();
    void Init(Eva::EmMaterialContainer* material, Eva::EmTextureContainer* texture, const void* data);
    int IsReady() const;
    void Request(const char* path);
    void Release();

    const void* m_data;                     // 0x00
    Eva::EmMaterialContainer* m_material;   // 0x08
    Eva::EmTextureContainer* m_texture;     // 0x10
    Battle::CharacterFileHandle* m_file;    // 0x18
};

struct ParticlePoolConfig {
    int m_count0;  // 0x00
    int m_count1;  // 0x04
    int m_count2;  // 0x08
    int m_count3;  // 0x0c
};

struct TraceResource {
    int IsReady() const;  // folded with ParticleResource::IsReady
    void Request(const char* path);  // folded with ParticleResource::Request
    ~TraceResource();
    void Init(Eva::EmMaterialContainer* material, Eva::EmTextureContainer* texture, const void* data);
    void Release();

    const void* m_data;                     // 0x00
    Eva::EmMaterialContainer* m_material;   // 0x08
    Eva::EmTextureContainer* m_texture;     // 0x10
    Battle::CharacterFileHandle* m_file;    // 0x18
};

struct ColorFadeResource {
    ~ColorFadeResource();
    void Init(const Eva::ColorFadeEffectDescription* data);
    int IsReady() const;
    void Request(const char* path);
    void Release();

    const Eva::ColorFadeEffectDescription* m_data;  // 0x00
    Battle::CharacterFileHandle* m_file;            // 0x08
};

// What ResourceContainer::RequestAlternate builds its spawn entry from.
// GUESS: names.
struct AlternateSource {
    int m_kind00;             // 1 attaches the effect with type 2
    unsigned char m_flags04;  // bit 0 sets bit 0 of SpawnEntry::m_flags20
    unsigned char m_pad05[3];
    float m_scale08;
    float m_scale0c;
    float m_scale10;
};

// Both owned allocation callers and the constructor establish size 0x178.
class ResourceContainer {
public:
    explicit ResourceContainer(const void* source);
    ~ResourceContainer();
    void Update();
    void Request(int type, int id, int pool_count, unsigned int load_flags);
    void Release(int force, int preserve_alternate);
    // Has no file: the container gets one spawn entry that is made here.
    void RequestAlternate(const AlternateSource* source, int type, int id);  // 0x140966b00, GUESS: name
    const ParticlePoolConfig* GetParticlePoolConfig(bool flag);
    unsigned int GetPoolSize(unsigned char type);
    const void* GetEntry(int index);

    std::string m_path;                                // 0x000 directory
    std::string m_name;                                // 0x020 base name
    Battle::CharacterFileHandle* m_file;                // 0x040 owned request
    std::vector<ObjectResource> m_objects;              // 0x048
    std::vector<ParticleResource> m_particles;          // 0x060
    std::vector<TraceResource> m_traces;                 // 0x078
    std::vector<LightMotionResource> m_light_motions;    // 0x090
    std::vector<ColorFadeResource> m_color_fades;        // 0x0a8
    Battle::CharacterFileTable m_files;                 // 0x0c0, nine slots
    Eva::EmMaterialContainer* m_material;               // 0x0e0
    Eva::EmTextureContainer* m_texture;                 // 0x0e8 borrowed from m_texture_resource
    Eva::EmMaterialContainer* m_trace_material;         // 0x0f0
    Eva::EmTextureContainer* m_trace_texture;           // 0x0f8
    int m_type;                                        // 0x100
    int m_id;                                          // 0x104
    int m_pool_count_a;                                // 0x108 active requests / pool multiplier
    int m_pool_count_b;                                // 0x10c requested pool multiplier
    int m_state;                                       // 0x110
    const void* m_source;                              // 0x118 borrowed path source
    int m_alternate;                                   // 0x120
    SpawnEntry* m_buffer;                                   // 0x128 owned optional allocation
    Common::TextureResource m_texture_resource;        // 0x130

private:
    void ApplyLoadedFiles();
    void LoadColorFades(const void* record);
    void LoadLightMotions(const void* record);
    void LoadObjects(const void* record);
    void LoadParticles(const void* record);
    void LoadTraces(const void* record);
    int BuildPath(std::string& path, int type, int id);
};
static_assert(sizeof(ResourceContainer) == 0x178, "two owned allocation callers");
static_assert(alignof(ResourceContainer) == 8, "owned member alignment");

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
