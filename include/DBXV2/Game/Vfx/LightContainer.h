#pragma once
#include <list>
#include <string>
#include <vector>
#include "Eva/EmMotion.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/TextureResource.h"
#include "Game/Vfx/Light.h"
#include "Job/Functor.h"
#include "Job/Helper.h"
#include "XG/Monitor.h"

namespace XG {
namespace Eva {
class EmMaterialContainer;
class EmObject;
class EmTextureContainer;
struct ColorFadeEffectDescription;
}  // namespace Eva

namespace Game {
namespace Vfx {

struct CreatedEffectRef {
    Effect* effect;  // 0x00
    int type;        // 0x08
    int pad0c;       // 0x0c
};

struct alignas(16) SpawnParams {
    unsigned int m_unk00;                       // 0x00
    unsigned int m_pad04;                       // 0x04
    void* m_unk08;                              // 0x08
    Eva::EmVector m_vec10;                      // 0x10
    Eva::EmVector m_vec20;                      // 0x20
    Eva::EmVector m_vec30;                      // 0x30
    Eva::EmVector m_vec40;                      // 0x40
    unsigned int m_pad50;                       // 0x50
    float m_unk54;                              // 0x54
    unsigned short m_flags;                     // 0x58
    unsigned char m_pad5a[0x0a];                // 0x5a
    int m_max_count;                            // 0x64
    unsigned int m_param68;                     // 0x68
    unsigned int m_pad6c;                       // 0x6c
    void* m_unk70;                              // 0x70
    std::vector<CreatedEffectRef>* m_created;   // 0x78
};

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

// This 0x110 caller prefix is not the complete allocation. Its external
// destructor also owns later members; full storage recovery is separate.
class ResourceContainer {
public:
    ~ResourceContainer();  // 0x140966560; body remains external
    const ParticlePoolConfig* GetParticlePoolConfig(bool flag);  // sub_140966850
    unsigned int GetPoolSize(unsigned char type);                // sub_1409668d0

    unsigned char m_pad00[0x20];
    std::string m_name;                                // 0x20..0x40
    Battle::CharacterFileHandle* m_file;               // 0x40; borrowed config file
    std::vector<ObjectResource> m_objects;             // 0x48..0x60
    std::vector<ParticleResource> m_particles;         // 0x60..0x78
    std::vector<TraceResource> m_traces;               // 0x78..0x90
    std::vector<LightMotionResource> m_light_motions;  // 0x90..0xa8
    std::vector<ColorFadeResource> m_color_fades;      // 0xa8..0xc0
    unsigned char m_padC0[0x20];
    Eva::EmMaterialContainer* m_material;              // 0xe0
    Eva::EmTextureContainer* m_texture;                // 0xe8
    unsigned char m_padF0[0x18];
    int m_pool_count_a;                                // 0x108
    int m_pool_count_b;                                // 0x10c
};

class IContainer : public Job::Helper {
public:
    virtual void vf00(const SpawnEntry* entry, const SpawnParams* params, int unk = 0) = 0;  // [0] +0x00
    virtual void vf01() = 0;                                                    // [1] +0x08
    virtual void vf02(void* arg) = 0;                                           // [2] +0x10
    virtual void vf03(void* a, int b, int c) = 0;                               // [3] +0x18
    virtual void vf04(void* owner, int id) = 0;                                 // [4] +0x20
    virtual void vf05() = 0;                                                    // [5] +0x28
    virtual void vf06(void* owner) = 0;                                         // [6] +0x30
    virtual void vf07(void* owner, int value) = 0;                              // [7] +0x38
    virtual void vf08(void* owner, int value) = 0;                              // [8] +0x40
    virtual void vf09(void* owner, int value) = 0;                              // [9] +0x48
    virtual void vf10(void* owner, int value) = 0;                              // [10] +0x50
    virtual void vf11(int a, unsigned short b, void* owner, int c) = 0;         // [11] +0x58
    virtual void vf12(void* owner) = 0;                                         // [12] +0x60
    virtual EffectSfix32 vf13(void* a, int b) = 0;                              // [13] +0x68
    virtual EffectSfix32 vf14(void* a, int b) = 0;                              // [14] +0x70
    virtual Effect* vf15(void* owner) = 0;                                      // [15] +0x78
    virtual void vf16() {}                                                      // [16] +0x80
    virtual int vf17(void* owner, int id) = 0;                                  // [17] +0x88
    virtual int vf18(void* owner) = 0;                                                     // [18] +0x90
    virtual void vf19(Job::QueuePrefix* q1, Job::QueuePrefix* q2, void* arg) = 0;  // [19] +0x98
    virtual void vf20(ResourceContainer* resource) = 0;                         // [20] +0xa0
    virtual void vf21(int value) = 0;                                           // [21] +0xa8
    virtual void vf22(int a, int b) = 0;                                        // [22] +0xb0
    virtual ~IContainer() {}                                                    // [23] +0xb8
};

class LightContainer : public IContainer {
public:
    explicit LightContainer(ResourceContainer* resource);
    ~LightContainer() override {
        Clear();
        for (std::list<Light*>::iterator it = m_chunks.begin(), end = m_chunks.end(); it != end; ) {
            Light* chunk = *it;
            if (chunk) {
                delete[] chunk;
            }
            it = m_chunks.erase(it);
        }
    }

    void vf00(const SpawnEntry* entry, const SpawnParams* params, int unk = 0) override;
    void vf01() override;
    void vf02(void* arg) override;
    void vf03(void* a, int b, int c) override;
    void vf04(void* owner, int id) override;
    void vf05() override;
    void vf06(void* owner) override;
    void vf07(void* owner, int value) override;
    void vf08(void* owner, int value) override;
    void vf09(void* owner, int value) override;
    void vf10(void* owner, int value) override;
    void vf11(int a, unsigned short b, void* owner, int c) override;
    void vf12(void* owner) override;
    EffectSfix32 vf13(void* a, int b) override;
    EffectSfix32 vf14(void* a, int b) override;
    Effect* vf15(void* owner) override;
    int vf17(void* owner, int id) override;
    int vf18(void* owner) override;
    void vf19(Job::QueuePrefix* q1, Job::QueuePrefix* q2, void* arg) override;
    void vf20(ResourceContainer* resource) override;
    void vf21(int value) override;
    void vf22(int a, int b) override;

    void JobCleanup(Job::HandlePrefix* job);

    ResourceContainer* m_resource;    // 0x20
    int m_chunk_size;                 // 0x28
    std::list<Light*> m_chunks;       // 0x30
    std::vector<Light*> m_free_pool;  // 0x40
    unsigned short m_used_count;      // 0x58
    std::list<Light*> m_active_list;  // 0x60
    Monitor m_monitor;                // 0x70
};

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
