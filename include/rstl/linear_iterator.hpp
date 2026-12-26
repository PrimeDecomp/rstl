#ifndef _RSTL_LINEAR_ITERATOR
#define _RSTL_LINEAR_ITERATOR

#include "rstl/RstlVersions.h"
#include "rstl/iterator.hpp"

namespace rstl {
template < typename T, typename Container, typename Alloc >
class const_linear_iterator {
public:
  typedef T value_type;
  typedef long difference_type;
  typedef random_access_iterator_tag iterator_category;

  const_linear_iterator(const Container* RSTL_LINEAR_ITERATOR_OWNER_CONST owner, int index)
  : mOwner(owner), mIndex(index) {}

  const T& operator*() const { return mOwner->mPtr[mIndex]; }
  const_linear_iterator& operator++() {
    ++mIndex;
    return *this;
  }
  const_linear_iterator operator++(int) {
    const_linear_iterator result = *this;
    ++mIndex;
    return result;
  }
  const_linear_iterator& operator+=(int count) {
    mIndex += count;
    return *this;
  }
  const_linear_iterator& operator-=(int count) {
    mIndex -= count;
    return *this;
  }
  const_linear_iterator operator+(int count) const {
    const_linear_iterator result = *this;
    result += count;
    return result;
  }
  const_linear_iterator operator-(int count) const {
    const_linear_iterator result = *this;
    result -= count;
    return result;
  }
  difference_type operator-(const const_linear_iterator& other) const {
    return mIndex - other.mIndex;
  }
  bool operator==(const const_linear_iterator& other) const {
    return mOwner == other.mOwner && mIndex == other.mIndex;
  }
  bool operator!=(const const_linear_iterator& other) const {
    return mOwner != other.mOwner || mIndex != other.mIndex;
  }

private:
  const Container* mOwner;
  int mIndex;
};

// Writable counterpart: dereferencing unshares the owner's buffer.
template < typename T, typename Container, typename Alloc >
class linear_iterator {
public:
  typedef T value_type;
  typedef long difference_type;
  typedef random_access_iterator_tag iterator_category;

  linear_iterator(Container* owner, int index) : mOwner(owner), mIndex(index) {}

  int index() const { return mIndex; }
  T& operator*() const { return (*mOwner)[mIndex]; }
  linear_iterator& operator++() {
    ++mIndex;
    return *this;
  }
  linear_iterator operator++(int) {
    linear_iterator result = *this;
    ++mIndex;
    return result;
  }
  linear_iterator& operator+=(int count) {
    mIndex += count;
    return *this;
  }
  linear_iterator operator+(int count) const {
    linear_iterator result = *this;
    result += count;
    return result;
  }
  linear_iterator& operator-=(int count) {
    mIndex -= count;
    return *this;
  }
  linear_iterator operator-(int count) const {
    linear_iterator result = *this;
    result -= count;
    return result;
  }
  difference_type operator-(const linear_iterator& other) const { return mIndex - other.mIndex; }
  bool operator==(const linear_iterator& other) const {
    return mOwner == other.mOwner && mIndex == other.mIndex;
  }
  bool operator!=(const linear_iterator& other) const {
    return mOwner != other.mOwner || mIndex != other.mIndex;
  }

private:
  Container* mOwner;
  int mIndex;
};

// Yields the same value for every position.
template < typename T >
class const_fill_iterator {
public:
  typedef T value_type;
  typedef long difference_type;
  typedef random_access_iterator_tag iterator_category;

  const_fill_iterator(const T* value, int index) : mValue(value), mIndex(index) {}

  const T& operator*() const { return *mValue; }
  const_fill_iterator& operator++() {
    ++mIndex;
    return *this;
  }
  const_fill_iterator operator++(int) {
    const_fill_iterator result = *this;
    ++mIndex;
    return result;
  }
  difference_type operator-(const const_fill_iterator& other) const {
    return mIndex - other.mIndex;
  }
  bool operator==(const const_fill_iterator& other) const {
    return mValue == other.mValue && mIndex == other.mIndex;
  }
  bool operator!=(const const_fill_iterator& other) const {
    return mValue != other.mValue || mIndex != other.mIndex;
  }

private:
  const T* mValue;
  int mIndex;
};
} // namespace rstl

#endif // _RSTL_LINEAR_ITERATOR
