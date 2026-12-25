#pragma once
// Expanded in every function that makes a D3D11 object. GUESS: the name.
#include <d3d11.h>
#include "XG/ErrorCode.h"

namespace XG {
namespace GE {

inline ErrorCode ToErrorCode(HRESULT hr) {
    switch (hr) {
        case S_OK: return kErrorCode_Success;
        case E_OUTOFMEMORY: return kErrorCode_Failed;
        case DXGI_ERROR_INVALID_CALL: return kErrorCode_InvalidArg;
        default: return kErrorCode_Error;
    }
}

}  // namespace GE
}  // namespace XG
