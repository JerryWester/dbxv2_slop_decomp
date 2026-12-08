#pragma once

#include "XG/Api.h"

namespace XG {
namespace Eva {

enum EmResult : int;

XGCORE_API EmResult Initialize();
XGCORE_API void Finalize();

}  // namespace Eva
}  // namespace XG
