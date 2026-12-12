#pragma once
#include "Game/Common/EgcConverter.h"

namespace XG { namespace Game { namespace Common {
// RTTI identifies this empty intermediate base of CharaCustomSpec. The reviewed
// three-slot API and sole data pointer are inherited from EgcConverter.
class EgcDefaultConverter : public EgcConverter {};
static_assert(sizeof(EgcDefaultConverter) == 0x10, "embedded converter extent");
}}}
