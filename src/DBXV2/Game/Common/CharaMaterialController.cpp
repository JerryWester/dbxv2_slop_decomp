#include "XG/Heap.h"
#include "Eva/EmDrawContext.h"
#include "Game/Common/CharaMaterialController.h"
#include "Game/Common/CharaTechniqueTable.h"

namespace XG {
namespace Game {
namespace Common {

static const Eva::EmMaterialCallbackId CALLBACK_PRE = static_cast<Eva::EmMaterialCallbackId>(1);
static const Eva::EmMaterialCallbackId CALLBACK_POST = static_cast<Eva::EmMaterialCallbackId>(3);

CharaMaterialController::CharaMaterialController(Eva::EmMaterialContainer* materials)
    : m_modifier(materials),
      m_selected(-1),
      m_translucent_callback(new (nullptr, -1, nullptr) EntranslucentMaterialCallback) {
    for (int i = 0; i < EXTRA_NUM; ++i) {
        m_extra_materials[i] = nullptr;
        m_extra_modifiers[i] = nullptr;
    }
}

inline void CharaMaterialController::ResetProfile(int index) {
    if (IsProfile(index)) {
        m_profiles[index].Reset();
        m_used.reset(index);
    }
}

CharaMaterialController::~CharaMaterialController() {
    Eva::EmMaterialContainer* mc = m_modifier.GetContainer();
    for (int i = 0; i < mc->GetSize(); ++i) {
        Eva::EmMaterial* mat = mc->GetMaterial(i);
        mat->UnregisterCallback(CALLBACK_PRE, m_translucent_callback);
    }
    if (m_extra_modifiers[0] != nullptr) {
        Eva::EmMaterialContainer* mc2 = m_extra_materials[0];
        for (int i = 0; i < mc2->GetSize(); ++i) {
            Eva::EmMaterial* mat = mc2->GetMaterial(i);
            mat->UnregisterCallback(CALLBACK_PRE, m_translucent_callback);
        }
    }
    if (m_translucent_callback != nullptr) {
        delete m_translucent_callback;
        m_translucent_callback = nullptr;
    }
    for (int i = 0; i < 8; ++i) {
        ResetProfile(i);
    }
}

void CharaMaterialController::EntranslucentMaterialCallback::Call(Eva::EmDrawContext* context,
                                                                 Eva::EmMaterial* material,
                                                                 Eva::EmMaterialCallbackId id) {
    const unsigned int alpha_blend = material->GetContextParameter()->IsAlphaBlend();
    material->GetContextParameter()->GetAlphaBlendType();
    if (alpha_blend) {
        const GE::Blend opaque = {0x1220122};
        context->GetGeDeviceContext()->SetBlendState(1, opaque);
        context->GetGeDeviceContext()->ApplyBlendState(1);
        context->GetGeDeviceContext()->SetBlendState(2, opaque);
        context->GetGeDeviceContext()->ApplyBlendState(2);
    }
}

void CharaMaterialController::PreProfileSettingMaterialCallback::Call(Eva::EmDrawContext* context,
                                                                     Eva::EmMaterial* material,
                                                                     Eva::EmMaterialCallbackId id) {
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    const float flags[4] = {static_cast<float>(m_flags), static_cast<float>(m_unk0c), 0.0f, 0.0f};
    device->SetVertexShaderConstantF(0x23, flags, 1);
}

void CharaMaterialController::PostProfileSettingMaterialCallback::Call(Eva::EmDrawContext* context,
                                                                      Eva::EmMaterial* material,
                                                                      Eva::EmMaterialCallbackId id) {
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    {
        const float zero[4] = {};
        device->SetVertexShaderConstantF(0xf6, zero, 1);
    }
    {
        const float defaults[5][4] = {
            {0.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 0.0f, 1.0f},
            {0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 0.0f, 1.0f},
        };
        device->SetPixelShaderConstantF(0x65, defaults[0], 5);
    }
    {
        const float zero[4] = {};
        device->SetVertexShaderConstantF(0x23, zero, 1);
    }
}

int CharaMaterialController::ApplyProfile() {
    if (m_selected == -1) return 0;
    const Profile* profile = GetProfile(m_selected);
    const int applied = ApplyTechniques(profile);
    const int extra_applied = ApplyExtraTechniques(profile);
    return applied && extra_applied;
}

int CharaMaterialController::SelectProfile(int profile) {
    if (IsProfile(profile)) {
        m_selected = profile;
        return 1;
    }
    return 0;
}

void CharaMaterialController::Profile::Reset() { *this = Profile(); }

inline int CharaMaterialController::AllocateProfile() {
    if (!m_used.all()) {
        for (unsigned int i = 0; i < PROFILE_NUM; ++i) {
            if (!m_used.test(i)) {
                m_used.set(i);
                m_profiles[i].Reset();
                return i;
            }
        }
    }
    return -1;
}

int CharaMaterialController::AddProfile(const ToonFlags& flags) {
    const int index = AllocateProfile();
    if (index == -1) return -1;
    MaterialModifier::TechniqueTable table;
    Eva::EmMaterialContainer* materials = m_modifier.GetContainer();
    for (int i = 0; i < materials->GetSize(); ++i) {
        Eva::EmMaterial* material = materials->GetMaterial(i);
        const int technique = material->GetTechIndex();
        std::string name(material->GetTechName());
        {
            std::string from("TOON");
            {
                std::string to("UNIF");
                if (flags.m_unk08) to = "TOON";
                table.Add(technique, FindTechnique(technique, name, flags, from, to));
            }
        }
    }
    Profile* profile = GetProfile(index);
    m_modifier.BuildTechniqueList(profile->m_techniques, table);
    profile->m_flags = flags;
    return index;
}

void CharaMaterialController::ClearProfiles() {
    for (int i = 0; i < PROFILE_NUM; ++i) ResetProfile(i);
}

void CharaMaterialController::RemoveProfile(int profile) { ResetProfile(profile); }

int CharaMaterialController::Restore() {
    const Profile profile;
    const int applied = ApplyTechniques(&profile);
    const int extra_applied = ApplyExtraTechniques(&profile);
    return applied && extra_applied;
}

int CharaMaterialController::ApplyTechniques(const Profile* profile) {
    const int result = m_modifier.Modify(profile->m_techniques);
    Eva::EmMaterialContainer* materials = m_modifier.GetContainer();
    for (int i = 0; i < materials->GetSize(); ++i) {
        Eva::EmMaterial* material = materials->GetMaterial(i);
        const unsigned long flags = profile->m_flags.bits.to_ulong();
        const auto found = m_callbacks.find(flags);
        if (found == m_callbacks.end()) {
            std::unique_ptr<PreProfileSettingMaterialCallback> pre =
                std::make_unique<PreProfileSettingMaterialCallback>(flags, profile->m_flags.m_unk04);
            std::unique_ptr<PostProfileSettingMaterialCallback> post =
                std::make_unique<PostProfileSettingMaterialCallback>();
            m_callbacks[flags] = ProfileCallbacks{std::move(pre), std::move(post)};
        }
        material->UnregisterCallback(CALLBACK_PRE, m_callbacks.at(flags).m_pre.get());
        material->RegisterCallback(CALLBACK_PRE, m_callbacks.at(flags).m_pre.get());
        material->UnregisterCallback(CALLBACK_POST, m_callbacks.at(flags).m_post.get());
        material->RegisterCallback(CALLBACK_POST, m_callbacks.at(flags).m_post.get());
        if (profile->m_flags.bits.to_ulong() & (1 << FLAG_TRANSLUCENT)) {
            material->RegisterCallback(CALLBACK_PRE, m_translucent_callback);
        } else {
            material->UnregisterCallback(CALLBACK_PRE, m_translucent_callback);
        }
    }
    return result;
}

int CharaMaterialController::ApplyExtraTechniques(const Profile* profile) {
    const TechniqueConverter converters[EXTRA_NUM] = {&CharaMaterialController::GetUnchangedTechnique};
    const ToonFlags& flags = profile->m_flags;
    for (unsigned int i = 0; i < EXTRA_NUM; ++i) {
        MaterialModifier* modifier = m_extra_modifiers[i];
        if (modifier == nullptr) continue;
        std::vector<int> techniques;
        MaterialModifier::TechniqueTable table;
        Eva::EmMaterialContainer* materials = GetExtraMaterials(i);
        for (int j = 0; j < materials->GetSize(); ++j) {
            const int technique = materials->GetMaterial(j)->GetTechIndex();
            table.Add(technique, (this->*converters[i])(technique, flags));
        }
        modifier->BuildTechniqueList(techniques, table);
        int result = 1;
        if (!modifier->Modify(techniques)) result = 0;
        for (int j = 0; j < materials->GetSize(); ++j) {
            Eva::EmMaterial* material = materials->GetMaterial(j);
            if (flags.bits.to_ulong() & (1 << FLAG_TRANSLUCENT)) {
                material->RegisterCallback(CALLBACK_PRE, m_translucent_callback);
            } else {
                material->UnregisterCallback(CALLBACK_PRE, m_translucent_callback);
            }
        }
        if (!result) return 0;
    }
    return 1;
}

CharaTechniqueTable::CharaTechniqueTable() : m_built(0) {}

inline CharaTechniqueTable::~CharaTechniqueTable() {
    m_built = 0;
    m_variants.clear();
}

int CharaTechniqueTable::GetVariant(std::string& variant, const std::string& name, const std::string& prefix,
                                    const std::string& separator) const {
    const size_t prefix_position = name.find(prefix);
    if (prefix_position != std::string::npos) {
        const size_t begin = prefix_position + prefix.size();
        const size_t end = name.find(separator);
        if (end != std::string::npos) {
            if (end == begin) {
                variant = "0000";
            } else {
                variant = name.substr(begin, end - begin);
            }
            return 1;
        }
    }
    return 0;
}

int CharaTechniqueTable::Build() {
    std::string prefix("TOON");
    std::string separator("_");
    std::string variant;
    std::string name;
    Eva::EmTechniqueContainer* techniques = Eva::EmTechniqueContainer::GetInstance();
    if (techniques == nullptr) return 0;
    const int count = techniques->GetSize();
    for (int i = 0; i < count; ++i) {
        const char* technique_name = techniques->GetName(i);
        if (technique_name == nullptr) continue;
        name = technique_name;
        int known = GetVariant(variant, name, prefix, separator);
        if (!known) known = GetVariant(variant, name, "TNUF", separator);
        if (!known) continue;
        auto found = m_variants.find(variant);
        if (found == m_variants.end()) {
            TechniqueMap techniques_of_variant;
            m_variants.emplace(variant, techniques_of_variant);
            found = m_variants.find(variant);
        }
        found->second.emplace(name, i);
    }
    m_built = 1;
    return 1;
}

int CharaTechniqueTable::Find(const std::string& name, const std::string& variant) const {
    if (m_built) {
        const auto techniques = m_variants.find(variant);
        if (techniques != m_variants.end()) {
            const TechniqueMap& map = techniques->second;
            const auto technique = map.find(name);
            if (technique != map.end()) return technique->second;
        }
    }
    return -1;
}

// The lowest 20 bits in base 32, the notation of the variants.
void CharaMaterialController::MakeVariant(std::string& variant, const std::bitset<32>& flags) {
    const std::string digits("0123456789abcdefghijklmnopqrstuv");
    variant = "";
    unsigned int value = flags.to_ulong();
    for (int i = 0; i < 4; ++i) {
        variant.insert(0, digits.substr(value % 32, 1));
        value /= 32;
    }
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
