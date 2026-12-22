#pragma once
#include "Afx/AppEvent.h"

namespace XG {

// The game's application events (vtable 0x140f63a68). OnInitProfile,
// OnInitialize, OnUpdate and OnFinalize are declared but not written yet;
// 0x1404bf450 creates the object.
class UserApp : public Afx::IEvent {
public:
    UserApp();
    virtual ~UserApp();

    ErrorCode OnInitProfile(Afx::Profile& profile) override;
    ErrorCode OnInitialize() override;
    void OnBoot(Afx::Mode mode, int arg) override;
    void OnUpdate(Afx::Mode mode) override;
    void OnPostUpdate() override;
    void OnPostRender() override;
    void OnSync() override;
    void OnReset(Afx::Mode mode) override;
    void OnFinalize() override;
    void OnLostDevice() override;
    ErrorCode OnResetDevice() override;
    void OnChangeInputDevice(bool pad) override;
    int OnWindowMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) override;

    static void OnWorkerThread(int event);  // 0x1400400a0, GUESS: name

private:
    bool m_unknown08;
    int m_unknown0c;  // nonzero: movies are released after the update instead of after the render
};

}  // namespace XG
