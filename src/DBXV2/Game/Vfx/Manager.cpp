#include "XG/Heap.h"
#include "Game/Vfx/Manager.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Vfx/LightContainer.h"
#include "Game/Vfx/ColorFadeContainer.h"
#include "Game/Vfx/IVfxOwner.h"
#include "Game/Battle/MobVfxParam.h"
#include "Game/Common/GameRenderPass.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

// The owned entry destructor calls the shared pointer-vector cleanup boundary.
// Keep that real SDK instantiation external, as in existing exact callers.
extern template void std::vector<XG::Game::Vfx::IContainer*>::_Tidy();

namespace XG { namespace Game { namespace Battle {
// Existing Shot::Manager caller contract; the lookup implementation is external.
struct SkillTableEntry {
    std::uint8_t m_unk00[0x0a];
    std::int16_t m_skillId0a;
    std::uint32_t m_flags0c;
};
extern const SkillTableEntry* LookupSkillEntry(int id, int flag);
}}}

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;

namespace Game {
namespace Vfx {

namespace {
// A read-only projection beyond the older ResourceContainer caller prefix.
// Its complete owning representation and lifetime are a separate unit.
struct ResourceRoutingView {
    unsigned char unknown00[0x100];
    int type;
    int id;
    unsigned char unknown108[0x18];
    int alternate;
};
static_assert(offsetof(ResourceRoutingView, type) == 0x100, "owned routing category");
static_assert(offsetof(ResourceRoutingView, id) == 0x104, "owned routing id");
static_assert(offsetof(ResourceRoutingView, alternate) == 0x120, "owned alternate flag");

inline const ResourceRoutingView* Routing(const ResourceContainer* resource) {
    return reinterpret_cast<const ResourceRoutingView*>(resource);
}

inline int SelectId(int type, int id, int current, int fallback) {
    if (type == 1) id = -1;
    if (id >= 0) return id;
    switch (type) {
    case 1:
    case 11:
        return current;
    case 2:
        return fallback;
    default:
        return 0;
    }
}
}

struct ManagerEntry {
    ResourceContainer* resource;
    std::vector<IContainer*> containers;

    ~ManagerEntry();
    void ForwardOwner(void* owner, int id, int mode);
    void Reset();
    void RemoveColorFade(void* owner);
    int Matches(int type, int id, int mode) const;
    void Forward12(void* owner);
    void Stop(void* owner, int id);
    void RemoveOwner(void* owner);
    int HasDefaultTransform(void* owner);
    int HasEffect(void* owner, int id);
    // C689: body deferred until the outside callee 0x140384060 is identified.
    void Dispatch(const MobVfxParam* param, int type);

    bool Selected(unsigned int mask) const {
        const ResourceRoutingView* routing = Routing(resource);
        if (!routing || routing->type == -1) return false;
        return (mask & (1u << (static_cast<unsigned int>(routing->type) & 31u))) != 0;
    }
};

struct ManagerLayoutChecks {
    static_assert(offsetof(Manager, m_file) == 0x08, "owned file handle");
    static_assert(offsetof(Manager, m_resources) == 0x10, "owned resource vector");
    static_assert(offsetof(Manager, m_entries) == 0x28, "owned entry vector");
    static_assert(offsetof(Manager, m_current_id) == 0x58, "owned current id");
    static_assert(offsetof(Manager, m_monitor) == 0x68, "owned monitor");
    static_assert(offsetof(Manager, m_callback) == 0x90, "owned callback");
    static_assert(offsetof(Manager, m_callback_context) == 0x98, "owned callback data");
    static_assert(offsetof(ManagerEntry, resource) == 0, "owned entry resource");
    static_assert(offsetof(ManagerEntry, containers) == 8, "owned entry container vector");
    static_assert(sizeof(ManagerEntry) == 0x20, "entry prefix used by owned methods");
};

Manager::Manager()
    : m_file(nullptr), m_unknown40(0), m_unknown48(0), m_unknown50(0),
      m_current_id(0), m_unknown5c(0), m_unknown60(0), m_monitor(0),
      m_callback(nullptr), m_callback_context(nullptr) {}

inline Manager::~Manager() {
    Func49A0();
    Common::ReleaseFile(m_file);
    m_file = nullptr;
}

void Manager::Func49A0() {
    MonitorLock lock(m_monitor);
    for (auto it = m_entries.begin(), end = m_entries.end(); it != end; ++it) {
        delete *it;
    }
    {
        std::vector<ManagerEntry*> empty;
        empty.swap(m_entries);
    }
    for (auto it = m_resources.begin(), end = m_resources.end(); it != end; ++it) {
        delete *it;
    }
    {
        std::vector<ResourceContainer*> empty;
        empty.swap(m_resources);
    }
}

void Manager::Func963930(IVfxOwner* owner, unsigned int mask, int mode) {
    std::for_each(m_entries.begin(), m_entries.end(), [owner, mask, mode](ManagerEntry* entry) {
        if (entry->Selected(mask)) entry->ForwardOwner(owner, -1, mode);
    });
}

void Manager::Func39D0(int mask) {
    std::for_each(m_entries.begin(), m_entries.end(), [mask](ManagerEntry* entry) {
        if (entry->Selected(static_cast<unsigned int>(mask))) entry->Reset();
    });
}

void Manager::Func963A60(IVfxOwner* owner) {
    std::for_each(m_entries.begin(), m_entries.end(), [owner](ManagerEntry* entry) {
        entry->RemoveColorFade(owner);
    });
}

int Manager::Func963B00(IVfxOwner* owner, int type, int id, int fallback) {
    ManagerEntry* entry = FindEntry(type, SelectId(type, id, m_current_id, fallback), 0);
    return entry ? entry->HasDefaultTransform(owner) : 0;
}

int Manager::Func963B70(IVfxOwner* owner, int effect, int type, int id, int fallback) {
    ManagerEntry* entry = FindEntry(type, SelectId(type, id, m_current_id, fallback), 0);
    return entry ? entry->HasEffect(owner, effect) : 0;
}

void Manager::Func963CF0(IVfxOwner* owner) {
    for (auto it = m_entries.begin(); it != m_entries.end(); ++it) {
        (*it)->Forward12(owner);
    }
}

void Manager::Stop(const MobVfxParam* param, int type, int id) {
    ManagerEntry* entry = FindEntry(type, id, 0);
    if (entry) entry->Stop(param->m_owner08, param->m_effectId00);
}

void Manager::Func964270(IVfxOwner* owner) {
    std::for_each(m_entries.begin(), m_entries.end(), [owner](ManagerEntry* entry) {
        entry->RemoveOwner(owner);
    });
}

void Manager::Play(const MobVfxParam* param, int type, int id, int flags, int value, int override_id) {
    if (m_callback) m_callback(param, type, id, &flags, value, override_id, m_callback_context);
    const int dispatch_mode = flags & 1;
    if (dispatch_mode == 0 && Common::GetFrameDeltaScale() < 0.1f) return;

    int current = override_id >= 0 ? override_id : m_current_id;
    if (type == 1) id = -1;
    if (id < 0) {
        switch (type) {
        case 1:
        case 11:
            id = current;
            break;
        case 2:
            id = param->m_owner08->vf14();
            break;
        default:
            id = 0;
            break;
        }
    }
    ManagerEntry* entry = FindEntry(type, id, (param->m_value58 >> 1) & 1);
    if (!entry) return;

    struct OutputRange { void* begin; void* end; };
    OutputRange* output;
    // The older request view leaves this optional output pointer opaque.
    std::memcpy(&output, reinterpret_cast<const unsigned char*>(param) + 0x78, sizeof(output));
    if (output) output->end = output->begin;
    if (dispatch_mode) entry->ForwardOwner(param->m_owner08, param->m_effectId00, value);
    else entry->Dispatch(param, type);
}

ManagerEntry* Manager::FindEntry(int type, int id, int mode) {
    if (type == 3) {
        const Battle::SkillTableEntry* skill = Battle::LookupSkillEntry(id, 0x40000);
        if (skill) {
            unsigned int subtype = 0;
            if (skill->m_flags0c & 0xf00) subtype = ((skill->m_flags0c >> 8) & 0xf) - 1;
            type = subtype == 5 ? 12 : static_cast<int>(subtype + 5);
            id = skill->m_skillId0a;
        }
    }
    for (auto it = m_entries.begin(), end = m_entries.end(); it != end; ++it) {
        if ((*it)->Matches(type, id, mode)) return *it;
    }
    return nullptr;
}

ManagerEntry::~ManagerEntry() {
    for (auto it = containers.begin(); it != containers.end(); ++it) {
        if (*it) {
            delete *it;
            *it = nullptr;
        }
    }
    containers.clear();
}

void ManagerEntry::ForwardOwner(void* owner, int id, int mode) {
    for (auto it = containers.begin(); it != containers.end(); ++it) (*it)->vf03(owner, id, mode);
}

void ManagerEntry::Reset() {
    for (auto it = containers.begin(); it != containers.end(); ++it) (*it)->vf05();
}

void ManagerEntry::RemoveColorFade(void* owner) {
    if (!containers.empty()) {
        ColorFadeContainer* color = static_cast<ColorFadeContainer*>(containers.at(4));
        if (color) color->RemoveByOwner(owner);
    }
}

int ManagerEntry::Matches(int type, int id, int mode) const {
    const ResourceRoutingView* routing = Routing(resource);
    if (!routing) return 0;
    if (mode == 0) return routing->type == type && routing->id == id && routing->alternate == 0;
    if (mode == 1) return routing->type == type && routing->id == id && routing->alternate != 0;
    return 0;
}

void ManagerEntry::Forward12(void* owner) {
    for (auto it = containers.begin(); it != containers.end(); ++it) (*it)->vf12(owner);
}

void ManagerEntry::Stop(void* owner, int id) {
    for (auto it = containers.begin(); it != containers.end(); ++it) (*it)->vf04(owner, id);
}

void ManagerEntry::RemoveOwner(void* owner) {
    for (auto it = containers.begin(); it != containers.end(); ++it) (*it)->vf06(owner);
}

int ManagerEntry::HasDefaultTransform(void* owner) {
    for (auto it = containers.begin(); it != containers.end(); ++it) {
        if (*it && (*it)->vf18(owner)) return 1;
    }
    return 0;
}

int ManagerEntry::HasEffect(void* owner, int id) {
    for (auto it = containers.begin(); it != containers.end(); ++it) {
        if (*it && (*it)->vf17(owner, id)) return 1;
    }
    return 0;
}

// GUESS names: borrowed caller-only views for the existing query boundaries.
struct CameraManagerView {
    const Eva::EmCamera* GetScreenCamera(unsigned int screen);  // 0x1400b90a0
};
struct MapCameraView {
    const Eva::EmCamera* GetCamera();  // ICF 0x140022660
};
struct CameraProviderView {
    const Eva::EmCamera* GetCamera();  // 0x140376380
};
struct CameraLinkPrefix {
    unsigned char unknown00[0x88];
    CameraProviderView* camera;  // 0x88
};
struct CameraStateView {
    unsigned char unknown00[0x18];
    CameraLinkPrefix* link;  // 0x18

    int GetFlag();  // ICF 0x1400431a0, C615 +0x0c int getter
    CameraProviderView* GetProvider() {
        return link ? link->camera : nullptr;
    }
};
static_assert(offsetof(CameraStateView, link) == 0x18, "borrowed camera link offset");
static_assert(offsetof(CameraLinkPrefix, camera) == 0x88, "borrowed camera provider offset");

extern CameraManagerView* dat_14157f168;
extern MapCameraView* dat_1415851c8;
extern CameraStateView* dat_1415681e0;

const Eva::EmCamera* Manager::GetCamera() {
    CameraManagerView* manager = dat_14157f168;
    if (manager) {
        unsigned int screen = 0;
        Common::GameRenderPass* render_pass =
            Singleton<Common::GameRenderPass>::GetInstancePtr();
        if (render_pass) screen = render_pass->GetDevidedScreenIndex();
        return manager->GetScreenCamera(screen);
    }
    MapCameraView* map = dat_1415851c8;
    if (map) return map->GetCamera();

    CameraStateView* state = dat_1415681e0;
    if (state) {
        CameraProviderView* camera = state->GetProvider();
        if (camera && state->GetFlag()) return camera->GetCamera();
    }
    return nullptr;
}

}  // namespace Vfx
}  // namespace Game
}  // namespace XG
