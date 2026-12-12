#pragma once
#include "Game/Menu/OggyBase.h"
#include "Job/Functor.h"

namespace XG {
namespace Game {
namespace Common {
// Definitions of OggyJobHelper::RegisterJob<T>. Retail emits one out-of-line
// copy per receiver type (LoadQuest 0x1405628a0) with the same by-value inline
// worker boundary as Job::Helper::RegisterJob<T> (Job/Functor.h).
template <class T>
inline Job::HandlePrefix* OggyJobHelper::RegisterJobImpl(Job::QueuePrefix* queue, T* receiver,
                                                         void (T::*callback)(Job::HandlePrefix*), void* owner) {
    void* job = queue->Submit(XG_NEW Job::Functor<T>(receiver, callback), owner);
    if (job) {
        m_list08.push_back(job);
    }
    return static_cast<Job::HandlePrefix*>(job);
}

template <class T>
Job::HandlePrefix* OggyJobHelper::RegisterJob(Job::QueuePrefix* queue, T* receiver,
                                              void (T::*callback)(Job::HandlePrefix*), void* owner) {
    return RegisterJobImpl(queue, receiver, callback, owner);
}
}  // namespace Common
}  // namespace Game
}  // namespace XG
