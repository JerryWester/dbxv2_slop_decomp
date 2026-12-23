#pragma once

namespace XG {
namespace Game {
namespace Common {
namespace Chat {

// Partial lifetime ABI; construction, full size and the log/display API are unreviewed.
class LogOggy {
public:
    virtual ~LogOggy();

    // GUESS: names. Expanded in LogView, defined there.
    unsigned int GetLineNum();
    void SetLines(unsigned int first, unsigned int last);
    void SetAlpha(float alpha);
private:
    friend class LogScrollView;  // C677: owned caller's inlined reset/handle access
    friend class LogView;
    void* m_handle;  // 0x08, passed to the manager's slot 25 before clearing.
    unsigned __int64 m_unknown10;
    unsigned __int64 m_unknown18;
    unsigned __int64 m_unknown20;
    unsigned __int64 m_unknown28;
    unsigned __int64 m_unknown30;
    unsigned __int64 m_unknown38;
    unsigned __int64 m_unknown40;
    unsigned __int64 m_unknown48;
};

}  // namespace Chat
}  // namespace Common
}  // namespace Game
}  // namespace XG
