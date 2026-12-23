#pragma once
#include "XG/Heap.h"

namespace XG {

class MapObject;
class MapNode;
class MapWorld;
class MapObjectModel;
struct MapDrawColor;
namespace Eva {
class EmDrawContext;
}

// Callbacks of map objects. Each kind has an interface (RTTI IMap*Functor) and
// a template around a plain function pointer (RTTI Map*Functor<void>).
// GUESS: names of the virtual functions, argument names and argument types.

// Asked before a part breaks.
class IMapBreakCheckCallbackFunctor {
public:
    virtual ~IMapBreakCheckCallbackFunctor() {}  // 0x140331310
    virtual IMapBreakCheckCallbackFunctor* Clone() const = 0;
    virtual int Invoke(void* arg1, void* arg2, void* arg3, void* arg4, void* arg5, void* arg6) = 0;
};

template <class T>
class MapBreakCheckCallbackFunctor : public IMapBreakCheckCallbackFunctor {
public:
    typedef int (*Callback)(void* arg1, void* arg2, void* arg3, void* arg4, void* arg5, void* arg6);
    explicit MapBreakCheckCallbackFunctor(Callback callback) : m_callback(callback) {}
    IMapBreakCheckCallbackFunctor* Clone() const override { return new MapBreakCheckCallbackFunctor(m_callback); }
    int Invoke(void* arg1, void* arg2, void* arg3, void* arg4, void* arg5, void* arg6) override {
        return m_callback(arg1, arg2, arg3, arg4, arg5, arg6);
    }

private:
    Callback m_callback;  // +0x08
};

// Told when a part has broken into its fragments.
class IMapBreakPartsCallbackFunctor {
public:
    virtual ~IMapBreakPartsCallbackFunctor() {}  // 0x140331390
    virtual IMapBreakPartsCallbackFunctor* Clone() const = 0;
    virtual int Invoke(void* arg) = 0;
};

template <class T>
class MapBreakPartsCallbackFunctor : public IMapBreakPartsCallbackFunctor {
public:
    typedef int (*Callback)(void* arg);
    explicit MapBreakPartsCallbackFunctor(Callback callback) : m_callback(callback) {}
    IMapBreakPartsCallbackFunctor* Clone() const override { return new MapBreakPartsCallbackFunctor(m_callback); }
    int Invoke(void* arg) override { return m_callback(arg); }

private:
    Callback m_callback;  // +0x08
};

// Asked before a model is drawn; 0 leaves the model out. The game has it only
// for member functions (RTTI MapDrawCallbackFunctor<Stage>).
class IMapDrawCallbackFunctor {
public:
    virtual ~IMapDrawCallbackFunctor() {}
    virtual IMapDrawCallbackFunctor* Clone() const = 0;
    virtual int Invoke(MapObjectModel* model, Eva::EmDrawContext* context, int flags, const MapDrawColor* color) = 0;
};

template <class T>
class MapDrawCallbackFunctor : public IMapDrawCallbackFunctor {
public:
    typedef int (T::*Callback)(MapObjectModel* model, Eva::EmDrawContext* context, int flags,
                               const MapDrawColor* color);
    MapDrawCallbackFunctor(T* receiver, Callback callback) : m_receiver(receiver), m_callback(callback) {}
    IMapDrawCallbackFunctor* Clone() const override { return new MapDrawCallbackFunctor(m_receiver, m_callback); }
    int Invoke(MapObjectModel* model, Eva::EmDrawContext* context, int flags, const MapDrawColor* color) override {
        return (m_receiver->*m_callback)(model, context, flags, color);
    }

private:
    T* m_receiver;        // +0x08
    Callback m_callback;  // +0x10
};

// Told when a part comes off its object.
class IMapBreakOffCallbackFunctor {
public:
    virtual ~IMapBreakOffCallbackFunctor() {}  // 0x140331350
    virtual IMapBreakOffCallbackFunctor* Clone() const = 0;
    virtual void Invoke(void* arg) = 0;
};

template <class T>
class MapBreakOffCallbackFunctor : public IMapBreakOffCallbackFunctor {
public:
    typedef void (*Callback)(void* arg);
    explicit MapBreakOffCallbackFunctor(Callback callback) : m_callback(callback) {}
    IMapBreakOffCallbackFunctor* Clone() const override { return new MapBreakOffCallbackFunctor(m_callback); }
    void Invoke(void* arg) override { m_callback(arg); }

private:
    Callback m_callback;  // +0x08
};

// Told when something enters or leaves the trigger volume of an object.
class IMapPhantomCallbackFunctor {
public:
    virtual ~IMapPhantomCallbackFunctor() {}  // 0x1403313d0
    virtual IMapPhantomCallbackFunctor* Clone() const = 0;
    virtual void Invoke(MapObject* object, int arg2, void* arg3, int arg4) = 0;
};

template <class T>
class MapPhantomCallbackFunctor : public IMapPhantomCallbackFunctor {
public:
    typedef void (*Callback)(MapObject* object, int arg2, void* arg3, int arg4);
    explicit MapPhantomCallbackFunctor(Callback callback) : m_callback(callback) {}
    IMapPhantomCallbackFunctor* Clone() const override { return new MapPhantomCallbackFunctor(m_callback); }
    void Invoke(MapObject* object, int arg2, void* arg3, int arg4) override { m_callback(object, arg2, arg3, arg4); }

private:
    Callback m_callback;  // +0x08
};

// Called when a part is updated.
class IMapUpdateCallbackFunctor {
public:
    virtual ~IMapUpdateCallbackFunctor() {}  // 0x140331410
    virtual IMapUpdateCallbackFunctor* Clone() const = 0;
    virtual void Invoke(void* arg, float elapsed) = 0;
};

template <class T>
class MapUpdateCallbackFunctor : public IMapUpdateCallbackFunctor {
public:
    typedef void (*Callback)(void* arg, float elapsed);
    explicit MapUpdateCallbackFunctor(Callback callback) : m_callback(callback) {}
    IMapUpdateCallbackFunctor* Clone() const override { return new MapUpdateCallbackFunctor(m_callback); }
    void Invoke(void* arg, float elapsed) override { m_callback(arg, elapsed); }

private:
    Callback m_callback;  // +0x08
};

// Called for a contact between a part and something else.
class IMapContactPointCallbackFunctor {
public:
    virtual ~IMapContactPointCallbackFunctor() {}  // 0x14032a030
    virtual IMapContactPointCallbackFunctor* Clone() const = 0;
    virtual void Invoke(void* arg1, void* arg2, void* arg3, void* arg4, int arg5) = 0;
};

template <class T>
class MapContactPointCallbackFunctor : public IMapContactPointCallbackFunctor {
public:
    typedef void (*Callback)(void* arg1, void* arg2, void* arg3, void* arg4, int arg5);
    explicit MapContactPointCallbackFunctor(Callback callback) : m_callback(callback) {}
    IMapContactPointCallbackFunctor* Clone() const override { return new MapContactPointCallbackFunctor(m_callback); }
    void Invoke(void* arg1, void* arg2, void* arg3, void* arg4, int arg5) override {
        m_callback(arg1, arg2, arg3, arg4, arg5);
    }

private:
    Callback m_callback;  // +0x08
};

}  // namespace XG
