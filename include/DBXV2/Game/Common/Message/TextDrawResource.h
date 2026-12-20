#pragma once

namespace XG {
namespace Game {
namespace Common {
namespace Message {

// Shared five-slot interface. Method names are derived from behavior (#1321).
class TextDrawResource {
public:
    virtual ~TextDrawResource() {}
    virtual void Request() = 0;
    virtual int IsLoading() = 0;
    virtual int IsReady() = 0;
    virtual void Release() = 0;
};

}  // namespace Message
}  // namespace Common
}  // namespace Game
}  // namespace XG
