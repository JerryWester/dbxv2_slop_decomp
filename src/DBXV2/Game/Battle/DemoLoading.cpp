#include "XG/Heap.h"
#include "XG/HeapManager.h"
#include "Game/Battle/DemoLoading.h"

namespace XG { namespace Game { namespace Battle {

namespace {

const IDemo::Step s_steps[DemoLoading::kStepCount] = {
    {-1.0f, -1, "Wait"}, {-1.0f, -1, "Main"}, {0.2f, 3, "Complete"}, {-1.0f, -1, "End"},
};

}  // namespace

inline DemoLoading::DemoLoading() {
    m_steps08 = s_steps;
    m_count10 = kStepCount;
}

DemoLoading* DemoLoading::Create() {
    return new (nullptr, -1, nullptr) DemoLoading();
}

void DemoLoading::Leave(int step) {
    switch (step) {
    case kWait: LeaveWait(); break;
    case kMain: LeaveMain(); break;
    case kComplete: LeaveComplete(); break;
    case kEnd: LeaveEnd(); break;
    }
}

void DemoLoading::Enter(int step) {
    switch (step) {
    case kWait: EnterWait(); break;
    case kMain: EnterMain(); break;
    case kComplete: EnterComplete(); break;
    case kEnd: EnterEnd(); break;
    }
}

void DemoLoading::EnterEnd() {
    m_flags1c |= 1;
}

void DemoLoading::Execute(int step, float time) {
    switch (step) {
    case kWait: ExecuteWait(time); break;
    case kMain: ExecuteMain(time); break;
    case kComplete: ExecuteComplete(time); break;
    case kEnd: ExecuteEnd(time); break;
    }
}

}}}  // namespace XG::Game::Battle
