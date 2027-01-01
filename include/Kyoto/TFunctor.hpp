#ifndef _TFUNCTOR_HPP
#define _TFUNCTOR_HPP
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "rstl/types.h"
#include "string.h"

// Prime-correlated names. Native callbacks store a bridge, borrowed object, and 16 method bytes.
class CMethodPtrStore {
public:
  typedef void (*DummyFunctor)();
  CMethodPtrStore() { memset(mFuncStorage, 0, sizeof(mFuncStorage)); }
  CMethodPtrStore(const void* method, int size) {
#if RSTL_RETAIL_CORRUPTION
    memset(mFuncStorage, 0, sizeof(mFuncStorage));
#endif
    memcpy(mFuncStorage, method, size);
  }
  bool IsNull() const {
    for (int i = 0; i < ARRAY_SIZE(mFuncStorage); ++i) {
      if (mFuncStorage[i] != 0) {
        return false;
      }
    }

    return true;
  }

  const void* GetMethodPointer() const { return mFuncStorage; }

private:
  union {
    DummyFunctor mFunc;
    char mFuncStorage[(sizeof(DummyFunctor) + 15) & ~15];
  };
};

// Guessed name
class TFunctor0 {
public:
  typedef void (*Functor)(const void* object, const void* method);

  TFunctor0(Functor functor, const void* object, const void* method, int size)
  : mFunctor(functor), mObject(object), mMethod(method, size) {}

  void operator()() const { mFunctor(mObject, mMethod.GetMethodPointer()); }

private:
  Functor mFunctor;
  const void* mObject;
  CMethodPtrStore mMethod;
};

template < class Arg1 >
class TFunctor1 {
public:
  typedef void (*Functor)(const void* object, const void* method, Arg1 arg1);

  TFunctor1() : mFunctor(nullptr), mObject(nullptr) {}
  TFunctor1(Functor functor, const void* object, const void* method, int size)
  : mFunctor(functor), mObject(object), mMethod(method, size) {}

  void operator()(Arg1 arg1) const { mFunctor(mObject, mMethod.GetMethodPointer(), arg1); }
  operator bool() const { return !mMethod.IsNull(); }

private:
  Functor mFunctor;
  const void* mObject;
  CMethodPtrStore mMethod;
};

// Guessed name
class TStaticCallback0 {
public:
  typedef void (*FunctionPtr)();

  static void Function(const void* object, const void* method) {
    FunctionPtr callback;
    memcpy(&callback, method, sizeof(callback));
    callback();
  }
};

class TFunctor0FromFunction {
public:
  typedef void (*FunctionPtr)();

  static TFunctor0 Make(FunctionPtr function) {
    char functionData[sizeof(function)];
    memcpy(functionData, &function, sizeof(function));
    return TFunctor0(TStaticCallback0::Function, nullptr, functionData, sizeof(function));
  }
};

template < typename P1 >
class TStaticCallback1 {
public:
  typedef void (*FunctionPtr)(P1);

  static void Function(const void* object, const void* method, P1 p1) {
    FunctionPtr callback;
    memcpy(&callback, method, sizeof(callback));
    callback(p1);
  }
};

template < typename P1 >
class TFunctor1FromFunction {
public:
  typedef void (*FunctionPtr)(P1);

  static TFunctor1< P1 > Make(FunctionPtr function) {
    char functionData[sizeof(function)];
    memcpy(functionData, &function, sizeof(function));
    return TFunctor1< P1 >(TStaticCallback1< P1 >::Function, nullptr, functionData,
                           sizeof(function));
  }
};

// Guessed name
template < class T >
class TNonStaticCallback0 {
public:
  typedef void (T::*MethodPtr)();

  static void Function(const void* object, const void* method) {
    MethodPtr callback;
    memcpy(&callback, method, sizeof(callback));
    (static_cast< T* >(const_cast< void* >(object))->*callback)();
  }
};

// Guessed name
template < class T >
class TFunctor0FromMethod {
public:
  typedef void (T::*MethodPtr)();

  static TFunctor0 Make(T& object, MethodPtr method) {
    char methodData[sizeof(method)];
    memcpy(methodData, &method, sizeof(method));
    return TFunctor0(TNonStaticCallback0< T >::Function, &object, methodData, sizeof(method));
  }
};

// Prime-correlated names; the Echoes bridge forwards one argument through a member pointer.
template < class T, typename P1 >
class TNonStaticCallback1 {
public:
  typedef void (T::*MethodPtr)(P1);

  static void Function(const void* object, const void* method, P1 p1) {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
    const MethodPtr* m = static_cast< const MethodPtr* >(method);
    MethodPtr _m;
    memcpy(&_m, m, sizeof(_m));
    (static_cast< T* >(const_cast< void* >(object))->*_m)(p1);
#else
    MethodPtr callback;
    memcpy(&callback, method, sizeof(callback));
    (static_cast< T* >(const_cast< void* >(object))->*callback)(p1);
#endif

  }
};

template < class T, typename P1 >
class TFunctor1FromMethod {
public:
  typedef void (T::*MethodPtr)(P1);
  static TFunctor1< P1 > Make(T& object, MethodPtr method) {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
    typedef TNonStaticCallback1< T, P1 > CallbackBridge;
    typedef typename TFunctor1< P1 >::Functor InternalFunctorPtr;

    InternalFunctorPtr bridgeFunc = CallbackBridge::Function;
#endif

    char methodData[sizeof(method)];
    memcpy(methodData, &method, sizeof(method));
    return TFunctor1< P1 >(
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
        bridgeFunc,
#else
        TNonStaticCallback1< T, P1 >::Function,
#endif
        &object, methodData, sizeof(method));
  }
};

template < typename Arg1, typename Arg2 >
class TFunctor2 {
public:
  typedef void (*Functor)(const void* object, const void* method, Arg1 arg1, Arg2 arg2);

  TFunctor2() : mFunctor(nullptr), mObject(nullptr) {}
  TFunctor2(Functor functor, const void* object, const void* method, int size)
  : mFunctor(functor), mObject(object), mMethod(method, size) {}

  void operator()(Arg1 arg1, Arg2 arg2) const {
    mFunctor(mObject, mMethod.GetMethodPointer(), arg1, arg2);
  }
  operator bool() const { return !mMethod.IsNull(); }

private:
  Functor mFunctor;
  const void* mObject;
  CMethodPtrStore mMethod;
};

// Guessed name
template < typename P1, typename P2 >
class TStaticCallback2 {
public:
  typedef void (*FunctionPtr)(P1, P2);

  static void Function(const void* object, const void* method, P1 p1, P2 p2) {
    FunctionPtr callback;
    memcpy(&callback, method, sizeof(callback));
    callback(p1, p2);
  }

  static TFunctor2< P1, P2 > Make(FunctionPtr function) {
    char methodData[sizeof(function)];
    memcpy(methodData, &function, sizeof(function));
    return TFunctor2< P1, P2 >(Function, nullptr, methodData, sizeof(function));
  }
};

// Prime-correlated names; the Echoes bridge copies and invokes a native member pointer.
template < class T, typename P1, typename P2 >
class TNonStaticCallback2 {
public:
  typedef void (T::*MethodPtr)(P1, P2);

  static void Function(const void* object, const void* method, P1 p1, P2 p2) {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
    const MethodPtr* m = static_cast< const MethodPtr* >(method);
    MethodPtr _m;
    memcpy(&_m, m, sizeof(_m));
    (static_cast< T* >(const_cast< void* >(object))->*_m)(p1, p2);
#else
    MethodPtr callback;
    memcpy(&callback, method, sizeof(callback));
    (static_cast< T* >(const_cast< void* >(object))->*callback)(p1, p2);
#endif

  }
};

template < class T, typename P1, typename P2 >
class TFunctor2FromMethod {
public:
  typedef void (T::*MethodPtr)(P1, P2);
  static TFunctor2< P1, P2 > Make(T& object, MethodPtr method) {
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
    typedef TNonStaticCallback2< T, P1, P2 > CallbackBridge;
    typedef typename TFunctor2< P1, P2 >::Functor InternalFunctorPtr;

    InternalFunctorPtr bridgeFunc = CallbackBridge::Function;
#endif

    char methodData[sizeof(method)];
    memcpy(methodData, &method, sizeof(method));
    return TFunctor2< P1, P2 >(
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
        bridgeFunc,
#else
        TNonStaticCallback2< T, P1, P2 >::Function,
#endif
        &object, methodData, sizeof(method));
  }
};

template < typename Arg1, typename Arg2, typename Arg3 >
class TFunctor3 {
public:
  typedef void (*Functor)(const void* object, const void* method, Arg1 arg1, Arg2 arg2, Arg3 arg3);

  TFunctor3() : mFunctor(nullptr), mObject(nullptr) {}
  TFunctor3(Functor functor, const void* object, const void* method, int size)
  : mFunctor(functor), mObject(object), mMethod(method, size) {}

  void operator()(Arg1 arg1, Arg2 arg2, Arg3 arg3) const {
    mFunctor(mObject, mMethod.GetMethodPointer(), arg1, arg2, arg3);
  }

  operator bool() const { return !mMethod.IsNull(); }

private:
  Functor mFunctor;
  const void* mObject;
  CMethodPtrStore mMethod;
};
// Guessed name
template < typename P1, typename P2, typename P3 >
class TStaticCallback3 {
public:
  typedef void (*FunctionPtr)(P1, P2, P3);

  static void Function(const void* object, const void* method, P1 p1, P2 p2, P3 p3) {
    FunctionPtr callback;
    memcpy(&callback, method, sizeof(callback));
    callback(p1, p2, p3);
  }
};

template < typename P1, typename P2, typename P3 >
class TFunctor3FromFunction {
public:
  typedef void (*FunctionPtr)(P1, P2, P3);

  static TFunctor3< P1, P2, P3 > Make(FunctionPtr function) {
    char functionData[sizeof(function)];
    memcpy(functionData, &function, sizeof(function));
    return TFunctor3< P1, P2, P3 >(TStaticCallback3< P1, P2, P3 >::Function, nullptr, functionData,
                                   sizeof(function));
  }
};

template < class T, typename P1, typename P2, typename P3 >
class TNonStaticCallback3 {
public:
  typedef void (T::*MethodPtr)(P1, P2, P3);

  static void Function(const void* object, const void* method, P1 p1, P2 p2, P3 p3) {
#if RSTL_PRIME1
    const MethodPtr* m = static_cast< const MethodPtr* >(method);
    MethodPtr _m;
    memcpy(&_m, m, sizeof(_m));
    (static_cast< T* >(const_cast< void* >(object))->*_m)(p1, p2, p3);
#else
    MethodPtr callback;
    memcpy(&callback, method, sizeof(callback));
    (static_cast< T* >(const_cast< void* >(object))->*callback)(p1, p2, p3);
#endif
  }
};

template < class T, typename P1, typename P2, typename P3 >
class TFunctor3FromMethod {
public:
  typedef void (T::*MethodPtr)(P1, P2, P3);

  static TFunctor3< P1, P2, P3 > Make(T& object, MethodPtr method) {
#if RSTL_PRIME1
    typedef TNonStaticCallback3< T, P1, P2, P3 > CallbackBridge;
    typedef typename TFunctor3< P1, P2, P3 >::Functor InternalFunctorPtr;

    InternalFunctorPtr bridgeFunc = CallbackBridge::Function;
#endif
    char methodData[sizeof(method)];
    memcpy(methodData, &method, sizeof(method));

    return TFunctor3< P1, P2, P3 >(
#if RSTL_PRIME1
        bridgeFunc,
#else
        TNonStaticCallback3< T, P1, P2, P3 >::Function,
#endif
        &object, methodData, sizeof(method));
  }
};

#if RSTL_PRIME1
template < class Arg1, typename R >
class TFunctor1R {
public:
  typedef R (*Functor)(const void* object, const void* func, Arg1 arg1);

  TFunctor1R() : mFunctor(nullptr), mObject(nullptr) {}
  TFunctor1R(Functor functor, const void* object, const void* func, int v)
  : mFunctor(functor)
  , mObject(object)
  , mMethod(func, v) {}

  R operator()(Arg1 arg1) const { return mFunctor(mObject, mMethod.GetMethodPointer(), arg1); }
  operator bool() const { return !mMethod.IsNull(); }

private:
  Functor mFunctor;
  const void* mObject;
  CMethodPtrStore mMethod;
};

template < typename Arg1, typename Arg2, typename R >
class TFunctor2R {
public:
  typedef R (*Functor)(const void* object, const void* func, Arg1 arg1, Arg2 arg2);

  TFunctor2R() : mFunctor(nullptr), mObject(nullptr) {}
  TFunctor2R(Functor functor, const void* object, const void* func, int v)
  : mFunctor(functor)
  , mObject(object)
  , mMethod(func, v) {}

  R operator()(Arg1 arg1, Arg2 arg2) const {
    return mFunctor(mObject, mMethod.GetMethodPointer(), arg1, arg2);
  }
  operator bool() const { return !mMethod.IsNull(); }

private:
  Functor mFunctor;
  const void* mObject;
  CMethodPtrStore mMethod;
};

template < typename Arg1, typename Arg2, typename Arg3, typename R >
class TFunctor3R {
public:
  typedef R (*Functor)(const void* object, const void* func, Arg1 arg1, Arg2 arg2, Arg3 arg3);

  TFunctor3R() : mFunctor(nullptr), mObject(nullptr) {}
  TFunctor3R(Functor functor, const void* object, const void* func, int v)
  : mFunctor(functor)
  , mObject(object)
  , mMethod(func, v) {}

  R operator()(Arg1 arg1, Arg2 arg2, Arg3 arg3) const {
    return mFunctor(mObject, mMethod.GetMethodPointer(), arg1, arg2, arg3);
  }

  operator bool() const { return !mMethod.IsNull(); }

private:
  Functor mFunctor;
  const void* mObject;
  CMethodPtrStore mMethod;
};
#else
CHECK_SIZEOF(CMethodPtrStore, 0x10)
#endif

#endif // _TFUNCTOR_HPP
