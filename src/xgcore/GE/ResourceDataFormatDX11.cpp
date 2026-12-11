#include "GE/Resource.h"

// DX11 side of ResourceDataFormat: maps the platform-independent channel
// description to a DXGI_FORMAT. Kept apart from GE/ResourceDataFormat.cpp,
// whose constructors call build out of line (#322, #507).

namespace XG {
namespace GE {

namespace {

constexpr unsigned __int64 MakeKey(unsigned int layout, unsigned int type) {
    return (static_cast<unsigned __int64>(type) << 16) | layout;
}

// One depth layout's accepted depth/stencil description and its DXGI format.
struct DepthStencilFormat {
    DepthStencilFormat(DataChannelType stencil_type_, StencilChannelLayout stencil_layout_,
                       DataChannelType depth_type_, unsigned int format_)
        : stencil_type(stencil_type_), stencil_layout(stencil_layout_), depth_type(depth_type_), format(format_) {}

    DataChannelType stencil_type;         // 0x00
    StencilChannelLayout stencil_layout;  // 0x04
    DataChannelType depth_type;           // 0x08
    unsigned int format;                  // 0x0c  DXGI_FORMAT
};

}  // namespace

// sub_180100b50: DXGI_FORMAT of a color layout/type pair, 0 when unsupported.
unsigned int ToDxgiFormat(DataChannelLayout layout, DataChannelType type) {
    switch (MakeKey(layout, type)) {
    case MakeKey(1, 1): return 2;
    case MakeKey(2, 1): return 6;
    case MakeKey(3, 1): return 10;
    case MakeKey(4, 1): return 16;
    case MakeKey(6, 1): return 26;
    case MakeKey(10, 1): return 67;
    case MakeKey(11, 1): return 34;
    case MakeKey(12, 1): return 41;
    case MakeKey(17, 1): return 54;
    case MakeKey(3, 2): return 11;
    case MakeKey(5, 2): return 24;
    case MakeKey(7, 2): return 28;
    case MakeKey(8, 2): return 87;
    case MakeKey(9, 2): return 88;
    case MakeKey(11, 2): return 35;
    case MakeKey(14, 2): return 86;
    case MakeKey(15, 2): return 85;
    case MakeKey(16, 2): return 49;
    case MakeKey(17, 2): return 56;
    case MakeKey(18, 2): return 61;
    case MakeKey(19, 2): return 65;
    case MakeKey(20, 2): return 71;
    case MakeKey(21, 2): return 71;
    case MakeKey(22, 2): return 74;
    case MakeKey(23, 2): return 77;
    case MakeKey(24, 2): return 80;
    case MakeKey(25, 2): return 83;
    case MakeKey(26, 2): return 95;
    case MakeKey(27, 2): return 98;
    case MakeKey(28, 2): return 98;
    case MakeKey(7, 3): return 29;
    case MakeKey(8, 3): return 91;
    case MakeKey(9, 3): return 93;
    case MakeKey(20, 3): return 72;
    case MakeKey(21, 3): return 72;
    case MakeKey(22, 3): return 75;
    case MakeKey(23, 3): return 78;
    case MakeKey(27, 3): return 99;
    case MakeKey(28, 3): return 99;
    case MakeKey(1, 4): return 3;
    case MakeKey(2, 4): return 7;
    case MakeKey(3, 4): return 12;
    case MakeKey(4, 4): return 17;
    case MakeKey(5, 4): return 25;
    case MakeKey(7, 4): return 30;
    case MakeKey(11, 4): return 36;
    case MakeKey(12, 4): return 42;
    case MakeKey(16, 4): return 50;
    case MakeKey(17, 4): return 57;
    case MakeKey(18, 4): return 62;
    case MakeKey(3, 5): return 13;
    case MakeKey(7, 5): return 31;
    case MakeKey(11, 5): return 37;
    case MakeKey(16, 5): return 51;
    case MakeKey(17, 5): return 58;
    case MakeKey(18, 5): return 63;
    case MakeKey(24, 5): return 81;
    case MakeKey(25, 5): return 84;
    case MakeKey(26, 5): return 96;
    case MakeKey(1, 6): return 4;
    case MakeKey(2, 6): return 8;
    case MakeKey(3, 6): return 14;
    case MakeKey(4, 6): return 18;
    case MakeKey(7, 6): return 32;
    case MakeKey(11, 6): return 38;
    case MakeKey(12, 6): return 43;
    case MakeKey(16, 6): return 52;
    case MakeKey(17, 6): return 59;
    case MakeKey(18, 6): return 64;
    default: return 0;
    }
}

// NON_MATCHING: retail LTCG keeps the sret pointer in r9 across the helper call
// and builds the result in a home slot before copying it (#507).
RawResourceDataFormat ResourceDataFormat::build(DataChannelLayout layout, DataChannelType type) {
    RawResourceDataFormat raw;
    if (layout == 0 && type == 0)
        raw.dxgi_format = 0;
    else
        raw.dxgi_format = ToDxgiFormat(layout, type);
    return raw;
}

// NON_MATCHING: retail initializes s_formats dynamically under a thread-safe
// static guard; plain cl /c folds the constant stores into static data (#553).
RawResourceDataFormat ResourceDataFormat::build(DepthChannelLayout depth_layout, DataChannelType depth_type,
                                                StencilChannelLayout stencil_layout, DataChannelType stencil_type) {
    static const DepthStencilFormat s_formats[4] = {
        DepthStencilFormat(DataChannelType(0), StencilChannelLayout(0), DataChannelType(0), 0),
        DepthStencilFormat(DataChannelType(4), StencilChannelLayout(1), DataChannelType(1), 20),  // DXGI_FORMAT_D32_FLOAT_S8X24_UINT
        DepthStencilFormat(DataChannelType(4), StencilChannelLayout(1), DataChannelType(2), 45),  // DXGI_FORMAT_D24_UNORM_S8_UINT
        DepthStencilFormat(DataChannelType(0), StencilChannelLayout(0), DataChannelType(0), 0),
    };
    RawResourceDataFormat raw;
    const DepthStencilFormat& entry = s_formats[depth_layout];
    if (entry.depth_type == depth_type && entry.stencil_layout == stencil_layout && entry.stencil_type == stencil_type)
        raw.dxgi_format = entry.format;
    return raw;
}

}  // namespace GE
}  // namespace XG
