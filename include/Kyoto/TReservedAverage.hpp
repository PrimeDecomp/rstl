#ifndef _TRESERVEDAVERAGE
#define _TRESERVEDAVERAGE
#include "rstl/RstlVersions.h"

#include "rstl/types.h"

#include "Kyoto/TAverage.hpp"

#include "rstl/optional_object.hpp"
#include "rstl/reserved_vector.hpp"

#if !RSTL_PRIME1
template < typename T >
T GetMaxValue(const T* values, int count) {
  const T* end = values + count;
  T maximum = *values++;
  for (; values < end; ++values) {
    if (maximum < *values) {
      maximum = *values;
    }
  }
  return maximum;
}
#endif

template < typename T, int N >
class TReservedAverage : public rstl::reserved_vector< T, N > {
public:
  TReservedAverage() {}
  TReservedAverage(const T& value) { this->resize(N, value); }
  void AddValue(const T& value);
  rstl::optional_object< T > GetAverage() const;
  rstl::optional_object< T > GetMax() const;
  rstl::optional_object< T > GetEntry(int idx) const;
};

template < typename T, int N >
inline void TReservedAverage< T, N >::AddValue(const T& value) {
#if RSTL_PRIME1
  RS_ASSERT(this->size() < this->capacity(), "rstl precondition");
  RS_ASSERT(this->size() < this->capacity(), "rstl precondition");
  RS_ASSERT(this->size() < this->capacity(), "rstl precondition");
  if (this->size() < this->capacity()) {
#else
  if (this->size() < N) {
#endif
    this->push_back(value);
  }
  const int last = this->size() - 1;
  for (int i = last; i > 0; --i) {
    this->operator[](i) = this->operator[](i - 1u);
  }
  this->operator[](0) = value;
}

template < typename T, int N >
inline rstl::optional_object< T > TReservedAverage< T, N >::GetAverage() const {
  if (this->empty()) {
    return rstl::optional_object_null();
#if RSTL_PRIME1
  } else {
    return GetAverageValue(this->data(), this->size());
  }
#else
  }
  return GetAverageValue(this->data(), this->size());
#endif
}

#if !RSTL_PRIME1
template < typename T, int N >
inline rstl::optional_object< T > TReservedAverage< T, N >::GetMax() const {
  if (this->empty()) {
    return rstl::optional_object_null();
  }
  return GetMaxValue(this->data(), this->size());
}
#endif

template < typename T, int N >
inline rstl::optional_object< T > TReservedAverage< T, N >::GetEntry(int idx) const {
  if (idx >= this->size()) {
    return rstl::optional_object_null();
  } else {
    return rstl::optional_object< T >(this->operator[](idx));
  }
}

#endif // _TRESERVEDAVERAGE
