#pragma once
#include "XG/Api.h"
#include "XG/Heap.h"
#include <string.h>

namespace XG {
namespace Eva { class EmTask; }
namespace Game {
namespace Common {

enum MainFrameCanvasTag {
    kMainFrameCanvasTag_0 = 0,          // GUESS names
    kMainFrameCanvasTag_1 = 1,
    kMainFrameCanvasTag_Num = 2,
};

class RENDERPASS_API MainFrameCapture {
public:
    struct CanvasInfo {
        unsigned int handle;            // 0x00
        int capture;                    // 0x04  set by OnCapture, drawn and cleared by the task
        int exist;                      // 0x08
        CanvasInfo() throw() : handle(0xffffffff), capture(0), exist(0) {}
        explicit CanvasInfo(unsigned int h) throw() : handle(h), capture(0), exist(0) {}
    };

    MainFrameCapture();
    ~MainFrameCapture();

    void Finalize();
    void Reset();
    void AddCanvasInfo(unsigned int handle);
    void OnCapture(MainFrameCanvasTag tag);
    const int ExistCapture(MainFrameCanvasTag tag) const;
    const unsigned int GetCanvasHandle(MainFrameCanvasTag tag) const;
    void MakeTask(unsigned int index);
    static void RenderMainFrameCapture(Eva::EmTask& task);

private:
    CanvasInfo* m_canvases;             // 0x00
    unsigned int m_canvas_capacity;     // 0x08
    unsigned int m_canvas_num;          // 0x0c
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
