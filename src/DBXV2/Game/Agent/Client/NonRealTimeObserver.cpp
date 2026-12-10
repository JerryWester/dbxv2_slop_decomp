#include "Game/Agent/Client/NonRealTimeObserver.h"

namespace XG {
namespace Game {
namespace Agent {
namespace Client {

inline void NonRealTimeObserver::Finalize() {
    if (m_client40f8 != nullptr) {
        m_client40f8->Stop();
        if (m_client40f8 != nullptr) {
            delete m_client40f8;
        }
        m_client40f8 = nullptr;

        m_sub0008.Reset();
        m_sub02d8.Reset();
        m_unk4108 = 0;
        m_sub3768.Reset();

        m_flag17f4 = 0;
        for (unsigned char i = 0; i < 0x14; ++i) {
            m_arr17e0[i] = i;
        }
        m_flag27ac = 0;
        for (unsigned char i = 0; i < 0x14; ++i) {
            m_arr2798[i] = i;
        }
        m_flag3764 = 0;
        for (unsigned char i = 0; i < 0x14; ++i) {
            m_arr3750[i] = i;
        }

        m_sub3780.Reset();
        m_sub37a0.Clear();
        m_unk4168 = 0;
        m_list4130.Reset();
        m_unk4160 = nullptr;
        m_sub4110.Clear();
    }
}

NonRealTimeObserver::~NonRealTimeObserver() {
    Finalize();
}

}  // namespace Client
}  // namespace Agent
}  // namespace Game
}  // namespace XG
