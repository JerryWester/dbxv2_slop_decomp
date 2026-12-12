#pragma once
namespace XG {
// Values seen in code; names are GUESSES.
enum ErrorCode {
    kErrorCode_Success = 0,
    kErrorCode_Error = -1,
    kErrorCode_NotFound = -2,  // GUESS: no texture loader accepted the image
    kErrorCode_InvalidArg = -3,
    kErrorCode_InvalidName = -4,  // GUESS: Drv::Pad::GetDefaultRemap without a usable name
    kErrorCode_Failed = -6,  // 0xfffffffa: returned on bad desc / allocation failure
};
}  // namespace XG
