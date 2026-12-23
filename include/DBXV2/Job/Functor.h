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

// The form around a plain function (RTTI Functor<void>, vtable 0x14108c950).
template <> class Functor<void> : public IFunctor {
public:
    typedef void (*Callback)(HandlePrefix*);
    explicit Functor(Callback callback) : m_callback(callback) {}
    void Invoke(HandlePrefix* job) override { m_callback(job); }
private:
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

// The out-of-line RegisterJob<T> instantiations (e.g. LightContainer
// 0x1409569e0) copy the 16-byte callback into an aligned compiler temporary
// before operator new, the by-value argument copy of an inlined call. The
// same worker is inlined after a queue lookup in the 0xe6 wrappers
// (e.g. 0x1402b0130). GUESS: worker name; only its by-value boundary is
// evidenced.
template <class T>
inline HandlePrefix* Helper::RegisterJobImpl(QueuePrefix* queue, T* receiver, void (T::*callback)(HandlePrefix*), void* owner) {
    HandlePrefix* job = queue->Submit(XG_NEW Functor<T>(receiver, callback), owner);
    if (job) {
        m_jobs.push_back(job);
    }
    return job;
}

template <class T>
HandlePrefix* Helper::RegisterJob(QueuePrefix* queue, T* receiver, void (T::*callback)(HandlePrefix*), void* owner) {
    return RegisterJobImpl(queue, receiver, callback, owner);
}
}}
