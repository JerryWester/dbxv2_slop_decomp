#include "Drv/Pad/RemapManager.h"
#include "XG/Heap.h"
#include <cstring>

// Called in retail, not expanded.
extern template int std::string::compare(const std::string&) const noexcept;
extern template std::pair<std::map<std::string, XG::Drv::Pad::Remap>::iterator, bool>
std::map<std::string, XG::Drv::Pad::Remap>::_Try_emplace<const std::string&>(const std::string&);

namespace XG {
namespace Drv {
namespace Pad {

static_assert(sizeof(Remap) == 0x84, "Remap size");
static_assert(sizeof(RemapManager::Product) == 0x90, "Product size");
static_assert(sizeof(RemapManager) == 0x18, "RemapManager size");

bool RemapManager::is_remap_inited = false;

RemapManager::RemapManager() : m_remaps() {}

RemapManager::~RemapManager() {}

XG::ErrorCode RemapManager::Initialize() {
    for (unsigned int i = 0; i < sizeof(s_product_table) / sizeof(s_product_table[0]); ++i) {
        std::string name(s_product_table[i].name);
        m_remaps[name] = s_product_table[i].remap;
        if (is_remap_inited) {
            fix_deadzones(name);
        }
    }
    is_remap_inited = true;
    return kErrorCode_Success;
}

void RemapManager::Finalize() {
    m_remaps.clear();
    is_remap_inited = false;
}

void RemapManager::fix_deadzones(const std::string& name) {
    Remap* remap = const_cast<Remap*>(GetRemap(name));
    const Remap* def = GetDefaultRemap(name);
    if (remap && def) {
        for (int i = 0; i < 6; ++i) {
            remap->axes[0].deadzone = def->axes[0].deadzone;
            remap->axes[0].center = def->axes[0].center;
        }
    }
}

void RemapManager::RegisterRemap(const std::string& name, const Remap& remap) {
    m_remaps[name] = remap;
    if (is_remap_inited) {
        fix_deadzones(name);
    }
}

const Remap* RemapManager::GetDefaultRemap(const std::string& name) const {
    for (unsigned int i = 0; i < sizeof(s_product_table) / sizeof(s_product_table[0]); ++i) {
        if (std::strcmp(s_product_table[i].name, name.c_str()) == 0) {
            return &s_product_table[i].remap;
        }
    }

    static bool s_inited = false;
    static Remap s_default;
    if (!s_inited) {
        std::memset(s_default.axes, 0, sizeof(s_default.axes));
        s_default.axes[0].index = 0;
        s_default.axes[0].scale = 0x7fff;
        s_default.axes[1].index = 1;
        s_default.axes[1].scale = -0x7fff;
        s_default.axes[2].index = 2;
        s_default.axes[2].scale = 0x7fff;
        s_default.axes[3].index = 3;
        s_default.axes[3].scale = 0x7fff;
        s_default.axes[4].index = 4;
        s_default.axes[4].scale = 0x7fff;
        s_default.axes[5].index = 5;
        s_default.axes[5].scale = -0x7fff;

        static const unsigned char kDefaultButtons[32] = {
            0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
            18, 16, 17, 19, 20, 21, 26, 27, 22, 23, 24, 25, 28, 29, 30, 31,
        };
        std::memcpy(s_default.buttons, kDefaultButtons, sizeof(kDefaultButtons));
        s_inited = true;
    }
    return &s_default;
}

const Remap* RemapManager::GetRemap(const std::string& name) const {
    std::map<std::string, Remap>::const_iterator it = m_remaps.find(name);
    if (it != m_remaps.end()) {
        return &it->second;
    }
    return nullptr;
}

}  // namespace Pad
}  // namespace Drv
}  // namespace XG
