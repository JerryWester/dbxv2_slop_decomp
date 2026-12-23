#pragma once
#include <cstring>

namespace XG {
namespace Game {
namespace Battle {
class CharacterFileHandle;
}
namespace Common {

class Scene;

// Loads the lighting, environment and noise textures of the scenes and hands
// them to Scene (vtable 0x140fa3428). Request takes a slot, Update polls its
// file, SetUp passes the data to the scene and releases the file. The names
// ResourceSlot and LoadParameter come from RTTI, the others are GUESSES.
class SceneResourceManager {
public:
    enum { SLOT_NUM = 32 };

    enum Type {
        TYPE_LIGHTING,           // data/lighting/cmn_toon/cmn.emb
        TYPE_ENV_TOON,           // data/lighting/environment/<stage>.emb
        TYPE_OFF_ENV_TOON,       // data/lighting/environment/cmn.emb
        TYPE_NOISE,              // data/lighting/noise/<stage>.emb
        TYPE_ENV_TOON_BY_INDEX,  // data/lighting/environment/<name>.emb
        TYPE_NUM,
    };

    enum State {
        STATE_EMPTY = 1,
        STATE_LOADING,
        STATE_LOADED,
        STATE_SET_UP,
        STATE_FAILED,
    };

    struct LoadParameter {
        LoadParameter() : type(-1), index(-1) {}
        LoadParameter(int type, unsigned int index) : type(type), index(index) {}

        int type;
        unsigned int index;  // the stage, or the number of the name from 1
    };

    // What Scene returns for the textures; -1 without one.
    struct TextureIds {
        TextureIds() : env_toon(-1), noise(-1) {}

        int env_toon;
        int noise;
    };

    struct ResourceSlot {
        ResourceSlot() : file(nullptr), state(STATE_EMPTY) {}
        ~ResourceSlot() {}

        Battle::CharacterFileHandle* file;
        LoadParameter parameter;  // +0x08
        TextureIds ids;           // +0x10
        int state;                // +0x18
    };

    SceneResourceManager();
    virtual ~SceneResourceManager();

    // The ids of a slot that was set up; 0 for every other slot.
    int GetTextureIds(TextureIds& out, const unsigned int& slot) const;
    int IsLoadCompleted() const;
    // Returns the slot, or -1 without a free one and for a resource that is
    // already there but not valid in the scene.
    unsigned int Request(const LoadParameter& parameter);
    int SetUp(Scene* scene);
    void ReleaseFiles();
    void Clear();
    void Update();

private:
    unsigned int FindSlot(const LoadParameter& parameter) const;
    unsigned int FindEmptySlot() const;
    int IsState(unsigned int slot, int state) const;  // GUESS: name
    int SetUpSlot(unsigned int index, Scene* scene);
    void ReleaseFile(unsigned int slot);
    void ClearSlot(unsigned int slot);

    ResourceSlot m_slots[SLOT_NUM];  // +0x08
};
static_assert(sizeof(SceneResourceManager::ResourceSlot) == 0x20, "stride of the slots");
static_assert(sizeof(SceneResourceManager) == 0x408, "last slot at +0x3e8");

}  // namespace Common
}  // namespace Game
}  // namespace XG
