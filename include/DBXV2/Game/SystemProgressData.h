#pragma once

namespace XG {
namespace Game {

class SystemProgressData {
public:
    SystemProgressData();
    virtual ~SystemProgressData();

    void ResetStep1();
    int GetProgress() const;
    int IsStep4() const;
    int IsAtLeastStep3() const;
    int IsAtLeastStep2() const;
    int IsAtLeastStep4() const;
    void SetProgress(int progress);
    void SetProgressRaw(int progress);

private:
    int m_progress;  // +0x08 (valid range 0..5)
};

}  // namespace Game
}  // namespace XG
