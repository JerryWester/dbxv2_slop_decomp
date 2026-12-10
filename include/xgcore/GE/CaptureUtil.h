#pragma once
#include "XG/Api.h"

struct ID3D11Resource;

namespace XG {

template <class T>
struct Rect {
    T left;
    T top;
    T right;
    T bottom;
};

namespace GE {

struct RawSurface {
    void* unk00;
    void* unk08;
    ID3D11Resource* resource;  // 0x10
};

class XGCORE_API CaptureUtil {
public:
    enum Format {
        Format_BMP = 0,
        Format_PNG = 1,
    };

    static void Capture(RawSurface* surface, const char* path, const Rect<int>* rect, Format format);
    static void Capture(const char* path, const Rect<int>* rect, Format format);
};

}  // namespace GE
}  // namespace XG
