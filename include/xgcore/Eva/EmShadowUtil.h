#pragma once
// XG::Eva::EmShadowUtil: orthographic and LiSPSM shadow view/projection builders.
#include "XG/Api.h"
#include "Eva/EmMath.h"

namespace XG {
namespace Eva {

class XGCORE_API EmShadowUtil {
public:
    // GUESS: field names from CalcOrtho (0x180072dd0).
    struct ParamOrtho {
        EmVector light_dir;  // 0x00
        EmVector target;     // 0x10
        float width;         // 0x20
        float height;        // 0x24
        float distance;      // 0x28
        float znear;         // 0x2c
        float zfar;          // 0x30
    };

    // GUESS: field names from CalcLspsm (0x180072fb0).
    struct ParamLspsm {
        EmVector light_dir;  // 0x00
        EmVector cam_eye;    // 0x10
        EmVector cam_at;     // 0x20
        float fov_y;         // 0x30
        float znear;         // 0x34
        float zfar;          // 0x38
        float unk3c;         // 0x3c
        float unk40;         // 0x40
        float aspect;        // 0x44
    };

    static void CalcOrtho(EmMatrix& out_view, EmMatrix& out_proj, const ParamOrtho& param);
    static void CalcLspsm(EmMatrix& out_view, EmMatrix& out_proj, const ParamLspsm& param);
};

}  // namespace Eva
}  // namespace XG
