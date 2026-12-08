#ifndef _TLOADEDVAL
#define _TLOADEDVAL

#include "rstl/RstlVersions.h"
#include "rstl/types.h"

#include "string.h"

// Packed resource fields may start at any byte.
template < typename T >
class TLoadedVal {
public:
  TLoadedVal() {}
  TLoadedVal(T value) { Write(mValue, value); }
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1 && defined(__MWERKS__)
  const T& operator*() const { return *reinterpret_cast< const T* >(mValue); }
#else
  T operator*() const { return Read(mValue); }
#endif

  static T Read(const void* data) {
#ifdef __MWERKS__
    return *static_cast< const T* >(data);
#else
    T value;
    memcpy(&value, data, sizeof(value));
    return value;
#endif
  }

  static void Write(void* data, T value) {
#ifdef __MWERKS__
    *static_cast< T* >(data) = value;
#else
    memcpy(data, &value, sizeof(value));
#endif
  }

private:
  uchar mValue[sizeof(T)];
};

#endif // _TLOADEDVAL
