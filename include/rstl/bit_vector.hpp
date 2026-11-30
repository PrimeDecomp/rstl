#ifndef _RSTL_BIT_VECTOR
#define _RSTL_BIT_VECTOR

#include "rstl/RstlVersions.h"
#include "rstl/vector.hpp"

namespace rstl {
template < typename Alloc = rmemory_allocator >
class bit_vector {
  typedef vector< uint, Alloc > storage_type;

public:
  typedef Alloc allocator_type;

  class reference {
  public:
    reference(typename storage_type::iterator word, int bit) : mWord(word), mMask(1 << bit) {}
    operator bool() const { return (mMask & *mWord.get_pointer()) != 0; }
    reference& operator=(bool value) {
      if (value) {
        *mWord |= mMask;
      } else {
        *mWord &= ~mMask;
      }
      return *this;
    }

  private:
    typename storage_type::iterator mWord;
    int mMask;
  };

  class const_iterator {
  public:
    const_iterator(typename storage_type::const_iterator data, int bit, int)
    : mData(data), mCurrentBit(bit) {}
    int get_current_bit() const { return mCurrentBit; }

  protected:
    typename storage_type::const_iterator mData;
    int mCurrentBit;
  };

  class iterator : public const_iterator {
  public:
    iterator(typename storage_type::iterator data, int bit, int offset)
    : const_iterator(data, bit, offset), mData(data) {}

  private:
    typename storage_type::iterator mData;
  };

  bit_vector() : mSize(0) {}
  explicit bit_vector(CInputStream& in) : mSize(in.ReadInt32()), mData(in) {}
  bit_vector(int count, bool value) : mSize(0) {
    reserve(count);
    insert(begin(), count, value);
  }

  iterator begin() {
    RSTL_PRECONDITION(mSize >= 0);
    RSTL_PRECONDITION(mData.size() >= 0);
    return iterator(mData.begin(), 0, 0);
  }
  iterator end() {
    RSTL_PRECONDITION(mSize >= 0);
    return iterator(mData.begin(), mSize, 0);
  }
  void reserve(int count) { mData.reserve(get_data_size(count)); }
  // With push_back_unsafe, growth requires storage reserved beforehand.
  void push_back(bool value) {
    if (mSize % 32 == 0) {
#if RSTL_CORRUPTION
      uint zero = 0;
      mData.push_back_unsafe(zero);
#elif RSTL_VECTOR_PUSH_BACK_UNSAFE
      mData.push_back_unsafe(0u);
#else
      mData.push_back(0u);
#endif
    }
    set_bit(mSize++, value);
  }
  void insert(iterator at, int count, bool value) {
    int bit = at.get_current_bit();
    make_room(bit, count);
#if RSTL_BIT_VECTOR_COUNTED_INSERT
    for (int i = 0; i < count; ++i, ++bit) {
      set_bit(bit, value);
    }
#else
    while (count-- > 0) {
      set_bit(bit++, value);
    }
#endif
  }

  int size() const { return mSize; }
  reference at(int bit) { return reference(mData.begin() + get_real_index(bit), bit % 32); }
  reference operator[](int bit) { return at(bit); }
  bool operator[](int bit) const {
    const uint word = mData[bit / 32];
    return (word & (1 << (bit % 32))) != 0;
  }

  void PutTo(COutputStream& out) const {
    out.Put(mSize);
    mData.PutTo(out);
  }

private:
  bool get_bit(int bit) { return (mData[get_real_index(bit)] & get_real_bit_mask(bit)) != 0; }
  void set_bit(RSTL_BIT_VECTOR_SET_BIT_CONST int bit, bool value) {
    if (value) {
      mData[get_real_index(bit)] |= get_real_bit_mask(bit);
    } else {
      mData[get_real_index(bit)] &= ~get_real_bit_mask(bit);
    }
  }
  int get_real_index(int bit) { return bit / 32; }
  uint get_real_bit_mask(int bit) { return 1 << (bit % 32); }
  int get_data_size(int count) { return count / 32 + (count % 32 ? 1 : 0); }
  void make_room(int bit, int count) {
    int available = mData.size() * 32 - mSize;
#if RSTL_BIT_VECTOR_NAMED_GROW_WORD
    uint zero = 0;
#endif
    while (available < count) {
#if RSTL_BIT_VECTOR_NAMED_GROW_WORD
      mData.push_back_unsafe(zero);
#elif RSTL_VECTOR_PUSH_BACK_UNSAFE
      mData.push_back_unsafe(0u);
#else
      mData.push_back(0u);
#endif
      available += 32;
    }
    for (int i = mSize - 1; i >= bit; --i) {
      set_bit(i + count, get_bit(i));
    }
    mSize += count;
  }

  int mSize;
  storage_type mData;
};
} // namespace rstl
#endif // _RSTL_BIT_VECTOR
