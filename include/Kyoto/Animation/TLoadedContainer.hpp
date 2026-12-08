#ifndef _TLOADEDCONTAINER
#define _TLOADEDCONTAINER

#include "rstl/RstlVersions.h"
#include "rstl/types.h"
#include "Kyoto/Streams/CInputStream.hpp"
#include "string.h"

class TLoadedContainerBase {
protected:
  static void LoadSize(uint& size, CInputStream& in) { size = in.ReadLong(); }
};

template < typename Size, typename T >
class TArrayInPlaceBase : public TLoadedContainerBase {
public:
  int size() const { return mSize; }
  const uchar* GetFirstAddress() const { return reinterpret_cast< const uchar* >(&mSize + 1); }

protected:
  Size mSize;
};

template < typename Size, typename T >
class TVectorOfVaryingLengthItems : public TArrayInPlaceBase< Size, T > {
public:
  class const_iterator {
  public:
    const_iterator(const T* ptr, int count) : mPtr(ptr), mCount(count) {}
#if RSTL_PRIME1
    const_iterator(const const_iterator& other) : mPtr(other.mPtr), mCount(other.mCount) {}
#endif

    const_iterator& operator++() {
      --mCount;
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
      mPtr = reinterpret_cast< const T* >(mPtr->AfterEnd());
#else
      mPtr = mPtr->AfterEnd();
#endif
      return *this;
    }
    const T& operator*() const { return *mPtr; }
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1 && RSTL_VERSION >= RSTL_GM8P_00
    const T* operator->() const { return &**this; }
#else
    const T* operator->() const { return mPtr; }
#endif

    bool operator==(const const_iterator& other) const { return mCount == other.mCount; }
    bool operator!=(const const_iterator& other) const { return !(*this == other); }

  private:
    const T* mPtr;
    int mCount;
  };

// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  template < typename Stream >
  TVectorOfVaryingLengthItems(Stream& in)
#else
  explicit TVectorOfVaryingLengthItems(CInputStream& in)
#endif
  {
    this->LoadSize(this->mSize, in);
    int count = this->size();
    const T* ptr = reinterpret_cast< const T* >(this->GetFirstAddress());
    for (int i = 0; i < count; ++i) {
      new (const_cast< T* >(ptr)) T(in);
      ptr = ptr->AfterEnd();
    }
  }
  const uchar* AfterEnd() const;
  const_iterator begin() const {
    return const_iterator(reinterpret_cast< const T* >(this->GetFirstAddress()), this->size());
  }
  const_iterator end() const { return const_iterator(nullptr, 0); }
};

template < typename Size, typename T >
RSTL_KYOTO_ANIMATION_INLINE const uchar* TVectorOfVaryingLengthItems< Size, T >::AfterEnd() const {
  const_iterator it(begin());
  for (int remaining = this->size(); remaining > 0; --remaining) {
    ++it;
  }
  return reinterpret_cast< const uchar* >(&*it);
}

#endif // _TLOADEDCONTAINER
