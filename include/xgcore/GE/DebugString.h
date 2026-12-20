#pragma once
#include "XG/Api.h"

namespace XG {
namespace GE {

enum CommandType {};

XGCORE_API const char* GetFormatString(unsigned int format);
XGCORE_API const char* GetFormatLayoutString(unsigned int format);
XGCORE_API const char* GetCommandString(CommandType type);

}  // namespace GE
}  // namespace XG
