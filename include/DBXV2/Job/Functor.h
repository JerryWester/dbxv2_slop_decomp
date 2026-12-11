#pragma once
#include "Job/IFunctor.h"

namespace XG { namespace Job {
// Concrete receiver/member callback storage reviewed in Menu::Load.
template<class T> class Functor : public IFunctor {
public:
    typedef void (T::*Callback)(HandlePrefix*);
    Functor(T* receiver, const Callback& callback)
        : m_receiver(receiver), m_callback(callback) {}
    void Invoke(HandlePrefix* job) override {
        (m_receiver->*m_callback)(job);
    }
private:
    T* m_receiver;
    Callback m_callback;
};

// Borrowed queue view: only submission slot2 is reviewed. The queue accepts
// the allocated functor and returns a separately tracked job handle. The
// third argument is a pointer: QuestBattleTalk::vf03 passes its `this`, while
// Menu::Load passes null.
struct QueuePrefix {
    struct Dispatch {
        void* unknown_slots00[2];
        HandlePrefix* (*submit)(QueuePrefix*, IFunctor*, void*);
    };
    const Dispatch* dispatch;
    HandlePrefix* Submit(IFunctor* functor, void* owner) {
        return dispatch->submit(this, functor, owner);
    }
};

template <class T>
HandlePrefix* Helper::RegisterJob(QueuePrefix* queue, T* receiver, void (T::*callback)(HandlePrefix*), void* owner) {
    HandlePrefix* job = queue->Submit(XG_NEW Functor<T>(receiver, callback), owner);
    if (job) {
        m_jobs.push_back(job);
    }
    return job;
}
}}
