#include "GE/DebugString.h"

extern const char* const dat_18033e610[];
extern const char* const dat_18033e890[];
extern const char* const dat_18033e950[];

namespace XG {
namespace GE {

const char* GetFormatString(unsigned int format) {
    return dat_18033e890[static_cast<unsigned char>(format)];
}

const char* GetFormatLayoutString(unsigned int format) {
    return dat_18033e950[(format >> 8) & 3];
}

const char* GetCommandString(CommandType type) {
    return dat_18033e610[type];
}

}  // namespace GE
}  // namespace XG
