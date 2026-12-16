#pragma once
#include "Game/Battle/HudScouter/ObjectInfo.h"

namespace XG { namespace Game { namespace Battle { namespace HudScouter {
// Minimum inherited ABI view. The reviewed constructor uses only its receiver,
// calls ObjectInfo construction and installs this class's own table. Native
// allocation extent, additional untouched fields and original API/access remain
// unknown; all virtual behavior is inherited from the existing base view.
class ItemInfo : public ObjectInfo {
public:
    ItemInfo();
};
}}}}
