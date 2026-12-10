#pragma once
#include "XG/Api.h"
#include "XG/ErrorCode.h"
#include "XG/Singleton.h"
#include <map>
#include <string>

namespace XG {
namespace Drv {
namespace Pad {

struct Remap {
    struct Axis {
        int index;
        int center;
        int scale;
        int deadzone;
    };

    Axis axes[6];
    unsigned char buttons[32];
    int flags;
};

class XGCORE_API RemapManager : public XG::Singleton<RemapManager> {
public:
    struct Product {
        const char* name;
        Remap remap;
    };

    RemapManager();
    virtual ~RemapManager();

    XG::ErrorCode Initialize();
    void Finalize();
    void fix_deadzones(const std::string& name);
    void RegisterRemap(const std::string& name, const Remap& remap);
    const Remap* GetDefaultRemap(const std::string& name) const;
    const Remap* GetRemap(const std::string& name) const;

private:
    static const Product s_product_table[22];
    static bool is_remap_inited;

    std::map<std::string, Remap> m_remaps;
};

}  // namespace Pad
}  // namespace Drv
}  // namespace XG
