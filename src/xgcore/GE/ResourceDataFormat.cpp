#include "GE/Resource.h"

namespace XG {
namespace GE {

static_assert(sizeof(RawResourceDataFormat) == 8, "RawResourceDataFormat size");
static_assert(sizeof(ResourceDataFormat) == 8, "ResourceDataFormat size");

ResourceDataFormat::ResourceDataFormat(DataChannelLayout layout, DataChannelType type)
    : m_raw(build(layout, type)) {}

ResourceDataFormat::ResourceDataFormat(DepthChannelLayout depth_layout, DataChannelType depth_type,
                                       StencilChannelLayout stencil_layout, DataChannelType stencil_type)
    : m_raw(build(depth_layout, depth_type, stencil_layout, stencil_type)) {}

}  // namespace GE
}  // namespace XG
