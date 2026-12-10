#pragma once

namespace XG {
namespace Game {
namespace Corn {

// Partial lifetime ABI. Construction, complete size and scalar meanings are unreviewed.
class CTransDataBuffer {
public:
    virtual ~CTransDataBuffer();

private:
    unsigned __int64 m_unknown08;
    unsigned __int64 m_unknown10;
    void* m_buffer18;  // Freed through XG::HeapFree.
    void* m_buffer20;  // Freed independently, after m_buffer18.
    unsigned __int64 m_unknown28;
    unsigned __int64 m_unknown30;
};

}  // namespace Corn
}  // namespace Game
}  // namespace XG
