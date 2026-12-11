#pragma once
#include "Game/Menu/Main.h"
#include "Job/Functor.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Menu {

// Definition of MenuListenerList::AddJob<T>. It is kept out of Main.h because
// Job/Functor.h does not compile after the Windows headers some users include.
// Retail emits one out-of-line copy per receiver type (RoomControl
// 0x1405cf770, Event::TtlRoomControl 0x1408d8c10).
template <class T>
Job::HandlePrefix* MenuListenerList::AddJob(Job::QueuePrefix* queue, T* owner,
                                            void (T::*callback)(Job::HandlePrefix*), void* arg) {
    typename Job::Functor<T>::Callback local = callback;
    Job::IFunctor* functor = XG_NEW Job::Functor<T>(owner, local);
    Job::HandlePrefix* job = queue->Submit(functor, arg);
    if (job) m_list.push_back(job);
    return job;
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
