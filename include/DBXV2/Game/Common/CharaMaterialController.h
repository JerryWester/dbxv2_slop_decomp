#pragma once
#include <bitset>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "Eva/EmMaterial.h"
#include "Eva/EmMaterialContainer.h"
#include "Game/Common/MaterialModifier.h"
#include "Game/Common/ModelResourceBase.h"

namespace XG {
namespace Game {
namespace Common {

// Exchanges the techniques of the materials of a model for the ones that draw
// a set of ToonFlags. Each set is a profile; up to eight are prepared, one is
// applied. The class and callback names come from the RTTI, the others are
// guesses.
class CharaMaterialController {
public:
    explicit CharaMaterialController(Eva::EmMaterialContainer* materials);  // 0x140291210
    virtual ~CharaMaterialController();                                     // 0x140291500

    int ApplyProfile();                        // 0x140291a90, 0: nothing selected or an error
    int SelectProfile(int profile);            // 0x140291b20, 0: no such profile
    int AddProfile(const ToonFlags& flags);    // 0x140291bf0, -1: none free
    void ClearProfiles();                      // 0x140291f70
    void RemoveProfile(int profile);           // 0x140291fe0
    int Restore();                             // 0x140292780, applies an empty profile

private:
    enum { PROFILE_NUM = 8, EXTRA_NUM = 1 };
    enum { FLAG_TRANSLUCENT = 3, FLAG_STATUE = 13 };  // bits of ToonFlags

    struct Profile {
        Profile() {}
        void Reset();  // 0x140291b40

        std::vector<int> m_techniques;  // +0x00 by material
        ToonFlags m_flags;              // +0x18
    };

    // Draws the alpha blended materials without blending into the targets 1 and 2.
    class EntranslucentMaterialCallback : public Eva::IEmMaterialCallbackFunctor {
    public:
        EntranslucentMaterialCallback() {}
        virtual int vf01(Eva::EmMaterialCallbackId) const override { return 0; }
        virtual void Call(Eva::EmDrawContext* context, Eva::EmMaterial* material, Eva::EmMaterialCallbackId id);
    };

    // Hands the flags to the shader before a material is drawn.
    class PreProfileSettingMaterialCallback : public Eva::IEmMaterialCallbackFunctor {
    public:
        PreProfileSettingMaterialCallback(unsigned int flags, unsigned int unk04) : m_flags(flags), m_unk0c(unk04) {}
        virtual int vf01(Eva::EmMaterialCallbackId) const override { return 0; }
        virtual void Call(Eva::EmDrawContext* context, Eva::EmMaterial* material, Eva::EmMaterialCallbackId id);

        unsigned int m_flags;  // +0x08
        unsigned int m_unk0c;  // +0x0c ToonFlags::m_unk04
    };

    // Resets the constants of the profile after a material was drawn.
    class PostProfileSettingMaterialCallback : public Eva::IEmMaterialCallbackFunctor {
    public:
        PostProfileSettingMaterialCallback() {}
        virtual int vf01(Eva::EmMaterialCallbackId) const override { return 0; }
        virtual void Call(Eva::EmDrawContext* context, Eva::EmMaterial* material, Eva::EmMaterialCallbackId id);
    };

    struct ProfileCallbacks {
        std::unique_ptr<PreProfileSettingMaterialCallback> m_pre;
        std::unique_ptr<PostProfileSettingMaterialCallback> m_post;
    };

    typedef std::bitset<20> VariantFlags;  // four digits in base 32
    typedef int (CharaMaterialController::*TechniqueConverter)(int technique, const ToonFlags& flags);

    static bool IsProfile(int index) { return index >= 0 && static_cast<unsigned int>(index) < PROFILE_NUM; }
    Profile* GetProfile(int index) { return IsProfile(index) ? &m_profiles[index] : nullptr; }
    Eva::EmMaterialContainer* GetExtraMaterials(unsigned int index) {
        return index < EXTRA_NUM ? m_extra_materials[index] : nullptr;
    }
    int AllocateProfile();
    void ResetProfile(int index);
    int ApplyTechniques(const Profile* profile);       // 0x140292a20
    int ApplyExtraTechniques(const Profile* profile);  // 0x140292f60
    int GetUnchangedTechnique(int technique, const ToonFlags& flags);  // 0x14001f590 (folded), returns 0
    static void MakeVariant(std::string& variant, const VariantFlags& flags);  // 0x140293320
    int FindTechnique(int technique, const std::string& name, const ToonFlags& flags, const std::string& from,
                      const std::string& to);  // 0x140293ab0

    std::bitset<PROFILE_NUM> m_used;                          // +0x008
    Profile m_profiles[PROFILE_NUM];                          // +0x010
    Eva::EmMaterialContainer* m_extra_materials[EXTRA_NUM];   // +0x150
    MaterialModifier m_modifier;                              // +0x158
    MaterialModifier* m_extra_modifiers[EXTRA_NUM];           // +0x168
    int m_selected;                                           // +0x170, -1: none
    Eva::IEmMaterialCallbackFunctor* m_translucent_callback;  // +0x178 owned
    std::unordered_map<unsigned int, ProfileCallbacks> m_callbacks;  // +0x180 by flags
};

static_assert(sizeof(CharaMaterialController) == 0x1c0, "CharaMaterialController size");

}  // namespace Common
}  // namespace Game
}  // namespace XG
