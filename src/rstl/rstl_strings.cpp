#include "rstl/RstlVersions.h"
#include "rstl/algorithm.hpp"
#include "rstl/construct.hpp"
#include "rstl/string.hpp"

#if RSTL_CORRUPTION
#include "Kyoto/Alloc/CMemory.hpp"
#endif

#include "Kyoto/Streams/CInputStream.hpp"
#include "Kyoto/Streams/COutputStream.hpp"

#if RSTL_STRING_MUTABLE_NULL
#define MUTABLE_NULL_PREFIX
#else
#define MUTABLE_NULL_PREFIX const
#endif

namespace rstl {

#if !RSTL_STRING_INCLASS_NULL
template <>
MUTABLE_NULL_PREFIX char basic_string< char >::mNull = char_traits< char >::eos();

template <>
MUTABLE_NULL_PREFIX wchar_t basic_string< wchar_t >::mNull = char_traits< wchar_t >::eos();

template <>
MUTABLE_NULL_PREFIX char basic_string< char, case_insensitive_char_traits< char > >::mNull =
    case_insensitive_char_traits< char >::eos();

template <>
MUTABLE_NULL_PREFIX wchar_t
    basic_string< wchar_t, case_insensitive_char_traits< wchar_t > >::mNull =
        case_insensitive_char_traits< wchar_t >::eos();
#endif

// Prime owns its literal helpers in game translation units; later games define them here.
#if RSTL_STRING_OUT_OF_CLASS
string string_l(const char* data) {
  string::literal_t literal;
  return string(literal, data);
}

wstring wstring_l(const wchar_t* data) {
  wstring::literal_t literal;
  return wstring(literal, data);
}

istring istring_l(const char* data) {
  istring::literal_t literal;
  return istring(literal, data);
}
#endif

#if RSTL_ALLOCATOR_BASE_CLASS
#define INIT_ALLOCATOR(alloc) Alloc(alloc)
#define GET_ALLOCATOR(str) static_cast< const Alloc& >(str)
#else
#define INIT_ALLOCATOR(alloc) mAllocator(alloc)
#define GET_ALLOCATOR(str) (str).mAllocator
#endif

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >::basic_string(CInputStream& in, const Alloc& alloc)
: INIT_ALLOCATOR(alloc), mPtr(&mNull), mCow(nullptr), mSize(0) {
  _CharTp buffer[1025];
  int count = 0;
  _CharTp ch = in.Get< _CharTp >();
  while (ch != Traits::eos()) {
    buffer[count++] = ch;
    if (count == 1024) {
      buffer[1024] = Traits::eos();
      *this += buffer;
      count = 0;
    }
    ch = in.Get< _CharTp >();
  }
  if (count != 0) {
    buffer[count] = Traits::eos();
    *this += buffer;
  }
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >::basic_string(const _CharTp* data, int count,
                                                     const Alloc& alloc)
: INIT_ALLOCATOR(alloc) {
  if (count <= 0 && !*data) {
    mPtr = &mNull;
    mSize = 0;
    mCow = nullptr;
    return;
  }

  const pair< const _CharTp*, int > range = compute_length(data, count);
  const int len = range.second;
  internal_allocate(len + 1);
  mSize = len;
  Traits::copy(const_cast< _CharTp* >(mPtr), data, len);
  Traits::assign(const_cast< _CharTp& >(mPtr[len]), Traits::eos());
}

template < typename _CharTp, typename Traits, typename Alloc >
#if RSTL_STRING_CHAR_CTOR_ALLOCATOR
basic_string< _CharTp, Traits, Alloc >::basic_string(_CharTp value, const Alloc& alloc)
: INIT_ALLOCATOR(alloc)
#else
basic_string< _CharTp, Traits, Alloc >::basic_string(_CharTp value)
#endif
{
  internal_allocate(2);
  const_cast< _CharTp& >(mPtr[0]) = value;
  const_cast< _CharTp& >(mPtr[1]) = 0;
  mSize = 1;
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >::basic_string(int count, _CharTp value) {
  internal_allocate(count + 1);
  Traits::assign(const_cast< _CharTp* >(mPtr), count, value);
  Traits::assign(const_cast< _CharTp& >(mPtr[count]), Traits::eos());
  mSize = count;
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >::basic_string(const basic_string& other)
: INIT_ALLOCATOR(GET_ALLOCATOR(other)), mPtr(other.mPtr), mCow(other.mCow), mSize(other.mSize) {
  internal_reference();
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::append(const basic_string& other) {
  internal_prepare_to_write(length() + other.length(), true);
  Traits::copy(const_cast< _CharTp* >(mPtr) + length(), other.data(), other.length());
  mSize += other.length();
  Traits::assign(const_cast< _CharTp& >(mPtr[length()]), Traits::eos());
  return *this;
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::append(const _CharTp* data, int count) {
  const pair< const _CharTp*, int > range = compute_length(data, count);
  const int len = range.second;
  internal_prepare_to_write(mSize + len, true);
  Traits::copy(const_cast< _CharTp* >(mPtr) + length(), data, len);
  mSize += len;
  Traits::assign(const_cast< _CharTp& >(mPtr[length()]), Traits::eos());
  return *this;
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::append(int count, _CharTp value) {
  internal_prepare_to_write(mSize + count, true);
  Traits::assign(const_cast< _CharTp* >(mPtr) + length(), count, value);
  mSize += count;
  Traits::assign(const_cast< _CharTp& >(mPtr[length()]), Traits::eos());
  return *this;
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::append(const basic_string& other, int pos, int count) {
  const int start = internal_min(pos, other.length());
  const int len = internal_min(count == -1 ? other.length() : count, other.length() - start);
  internal_prepare_to_write(mSize + len, true);
  Traits::copy(const_cast< _CharTp* >(mPtr) + length(), other.data() + start, len);
  mSize += len;
  Traits::assign(const_cast< _CharTp& >(mPtr[length()]), Traits::eos());
  return *this;
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::insert(iterator at, const basic_string& other) {
  const int pos = at.index();
  internal_make_space(pos, other.length());
  Traits::copy(const_cast< _CharTp* >(mPtr) + pos, other.data(), other.length());
  return *this;
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::insert(iterator at, const _CharTp* data, int count) {
  const pair< const _CharTp*, int > range = compute_length(data, count);
  const int len = range.second;
  const int pos = at.index();
  internal_make_space(pos, len);
  Traits::copy(const_cast< _CharTp* >(mPtr) + pos, data, len);
  return *this;
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::insert(iterator at, int count, _CharTp value) {
  const int pos = at.index();
  internal_make_space(pos, count);
  Traits::assign(const_cast< _CharTp* >(mPtr) + pos, count, value);
  return *this;
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::insert(iterator at, _CharTp value) {
  const int pos = at.index();
  internal_make_space(pos, 1);
  Traits::assign(const_cast< _CharTp& >(mPtr[pos]), value);
  return *this;
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::insert(int pos, const basic_string& other) {
  const int start = internal_min(pos, length());
  internal_make_space(start, other.length());
  Traits::copy(const_cast< _CharTp* >(mPtr) + start, other.data(), other.length());
  return *this;
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::insert(int pos, const basic_string& other, int otherPos,
                                               int count) {
  const int start = internal_min(pos, length());
  const int otherStart = internal_min(otherPos, other.length());
  const int len = internal_min(count == -1 ? other.length() : count, other.length() - otherStart);
  internal_make_space(start, len);
  Traits::copy(const_cast< _CharTp* >(mPtr) + start, other.data() + otherStart, len);
  return *this;
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::insert(int pos, const _CharTp* data, int count) {
  const int start = internal_min(pos, length());
  const pair< const _CharTp*, int > range = compute_length(data, count);
  const int len = range.second;
  internal_make_space(start, len);
  Traits::copy(const_cast< _CharTp* >(mPtr) + start, data, len);
  return *this;
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::insert(int pos, int count, _CharTp value) {
  const int start = internal_min(pos, length());
  internal_make_space(start, count);
  Traits::assign(const_cast< _CharTp* >(mPtr) + start, count, value);
  return *this;
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::assign(const basic_string& other) {
  if (mCow && mCow == other.mCow) {
    return *this;
  }

  internal_dereference();
  mCow = other.mCow;
  mPtr = other.mPtr;
  mSize = other.mSize;
  internal_reference();
  return *this;
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::assign(const _CharTp* data, int count) {
  const pair< const _CharTp*, int > range = compute_length(data, count);
  const int len = range.second;
  internal_prepare_to_write(len, false);
  Traits::copy(const_cast< _CharTp* >(mPtr), data, len);
  mSize = len;
  Traits::assign(const_cast< _CharTp& >(mPtr[length()]), Traits::eos());
  return *this;
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::assign(int count, _CharTp value) {
  internal_prepare_to_write(count, false);
  Traits::assign(const_cast< _CharTp* >(mPtr), count, value);
  mSize = count;
  Traits::assign(const_cast< _CharTp& >(mPtr[length()]), Traits::eos());
  return *this;
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::assign(_CharTp value) {
  internal_prepare_to_write(1, false);
  Traits::assign(const_cast< _CharTp& >(mPtr[0]), value);
  Traits::assign(const_cast< _CharTp& >(mPtr[1]), Traits::eos());
  mSize = 1;
  return *this;
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::assign(const basic_string& other, int pos, int count) {
  const int start = internal_min(pos, length());
  const int len = internal_min(count == -1 ? other.length() : count, other.length() - start);
  internal_prepare_to_write(mSize + len, true);
  Traits::copy(const_cast< _CharTp* >(mPtr), other.data() + start, len);
  mSize = len;
  Traits::assign(const_cast< _CharTp& >(mPtr[length()]), Traits::eos());
  return *this;
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::replace(iterator first, iterator last,
                                                const basic_string& other) {
  return internal_replace(first, last, other.begin(), other.end());
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::replace(iterator first, iterator last, const _CharTp* data,
                                                int count) {
  const pair< const _CharTp*, int > range = compute_length(data, count);
  return internal_replace(first, last, data, range.first);
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::replace(iterator first, iterator last, int count,
                                                _CharTp value) {
  return internal_replace(first, last, const_fill_iterator< _CharTp >(&value, 0),
                          const_fill_iterator< _CharTp >(&value, count));
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::replace(int pos, int count, const basic_string& other) {
  const pair< iterator, iterator > range = range_iterator(pos, count);
  return replace(range.first, range.second, other);
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::replace(int pos, int count, const basic_string& other,
                                                int otherPos, int otherCount) {
  const pair< iterator, iterator > range = range_iterator(pos, count);
  const pair< const_iterator, const_iterator > otherRange =
      other.range_iterator(otherPos, otherCount);
  return replace(range.first, range.second, otherRange.first, otherRange.second);
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::replace(int pos, int count, const _CharTp* data,
                                                int dataCount) {
  const pair< iterator, iterator > range = range_iterator(pos, count);
  return replace(range.first, range.second, data, dataCount);
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::replace(int pos, int count, int valueCount, _CharTp value) {
  const pair< iterator, iterator > range = range_iterator(pos, count);
  return replace(range.first, range.second, valueCount, value);
}

template < typename _CharTp, typename Traits, typename Alloc >
void basic_string< _CharTp, Traits, Alloc >::PutTo(COutputStream& out) const {
#if RSTL_STRING_PUT_UNTIL_NULL
  int i = 0;
  while (true) {
    const _CharTp c = (*this)[i];
    out.Put(c);
    ++i;
    if (c == Traits::eos()) {
      break;
    }
  }
#else
  for (int i = 0; i < length() + 1; ++i) {
    out.Put((*this)[i]);
  }
#endif
}

template < typename _CharTp, typename Traits, typename Alloc >
void basic_string< _CharTp, Traits, Alloc >::resize(int count, _CharTp value) {
  const int len = length();
  if (len != count) {
    internal_prepare_to_write(count, true);
    if (count > length()) {
      Traits::assign(const_cast< _CharTp* >(mPtr) + length(), count - length(), value);
    }
    mSize = count;
    Traits::assign(const_cast< _CharTp& >(mPtr[count]), Traits::eos());
  }
}

template < typename _CharTp, typename Traits, typename Alloc >
void basic_string< _CharTp, Traits, Alloc >::clear() {
  internal_dereference();
  mSize = 0;
  mPtr = &mNull;
  mCow = 0;
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >& basic_string< _CharTp, Traits, Alloc >::erase(iterator at) {
  const int pos = at.index();
  internal_prepare_to_write(length(), true);
  Traits::copy(const_cast< _CharTp* >(mPtr + pos), mPtr + pos + 1, length() - pos);
  mSize -= 1;
  return *this;
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >&
basic_string< _CharTp, Traits, Alloc >::erase(const iterator first, const iterator last) {
  const int start = first.index();
  const int removed = rstl::distance(first, last);
  internal_prepare_to_write(length(), true);
  Traits::copy(const_cast< _CharTp* >(mPtr + start), mPtr + start + removed,
               length() - start + 1 - removed);
  mSize -= removed;
  return *this;
}

template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >& basic_string< _CharTp, Traits, Alloc >::erase(int pos,
                                                                                      int count) {
  const int start = internal_min(pos, length());
  const int removed = internal_min(count == -1 ? mSize : count, mSize - start);

  internal_prepare_to_write(length(), true);
  Traits::copy(const_cast< _CharTp* >(mPtr + start), mPtr + start + removed,
               length() - start + 1 - removed);
  mSize -= removed;
  return *this;
}

template < typename S, typename D >
D copy_n(S src, int count, D dest) {
  for (int i = 0; i < count; ++i, ++src, ++dest) {
    *dest = *src;
  }
  return dest;
}

template < typename _CharTp, typename Traits, typename Alloc >
int basic_string< _CharTp, Traits, Alloc >::copy(_CharTp* out, int count, int pos) const {
  if (count == 0) {
    return 0;
  }

  int len = length() - pos;
  if (len > count) {
    len = count;
  }
  if (len < 0) {
    len = 0;
  }
  copy_n(mPtr + pos, len, out);
  return len;
}

template < typename _CharTp, typename Traits, typename Alloc >
void basic_string< _CharTp, Traits, Alloc >::swap(basic_string& other) {
  if (GET_ALLOCATOR(*this) == GET_ALLOCATOR(other)) {
    rstl::swap(mPtr, other.mPtr);
    rstl::swap(mCow, other.mCow);
    rstl::swap(mSize, other.mSize);
  } else {
    basic_string tmp(*this);
    *this = other;
    other = tmp;
  }
}

template < typename _CharTp, typename Traits, typename Alloc >
typename basic_string< _CharTp, Traits, Alloc >::iterator
basic_string< _CharTp, Traits, Alloc >::position_iterator(int pos) {
  if (pos == -1 || pos >= length()) {
    return writable_end();
  }

  return writable_begin() + pos;
}

template < typename _CharTp, typename Traits, typename Alloc >
typename basic_string< _CharTp, Traits, Alloc >::const_iterator
basic_string< _CharTp, Traits, Alloc >::position_iterator(int pos) const {
  if (pos == -1 || pos >= length()) {
    return end();
  }

  return begin() + pos;
}

template < typename _CharTp, typename Traits, typename Alloc >
pair< typename basic_string< _CharTp, Traits, Alloc >::iterator,
      typename basic_string< _CharTp, Traits, Alloc >::iterator >
basic_string< _CharTp, Traits, Alloc >::range_iterator(int pos, int count) {
  iterator first = position_iterator(pos);
  iterator last =
      count != -1 && pos + count < static_cast< int >(size()) ? first + count : writable_end();
  return pair< iterator, iterator >(first, last);
}

template < typename _CharTp, typename Traits, typename Alloc >
pair< typename basic_string< _CharTp, Traits, Alloc >::const_iterator,
      typename basic_string< _CharTp, Traits, Alloc >::const_iterator >
basic_string< _CharTp, Traits, Alloc >::range_iterator(int pos, int count) const {
  const_iterator first = position_iterator(pos);
  const_iterator last = count != -1 && pos + count < length() ? first + count : end();
  return pair< const_iterator, const_iterator >(first, last);
}

template < typename _CharTp, typename Traits, typename Alloc >
void basic_string< _CharTp, Traits, Alloc >::internal_allocate(int size) {
  Alloc::allocate(reinterpret_cast< uchar*& >(mCow), sizeof(control) + sizeof(_CharTp) * size);
  mPtr = reinterpret_cast< _CharTp* >(mCow + 1);
  mCow->mCapacity = size;
  mCow->mRefCount = 1;
}

template < typename _CharTp, typename Traits, typename Alloc >
void basic_string< _CharTp, Traits, Alloc >::internal_dereference() {
  if (mCow && --mCow->mRefCount == 0) {
#if RSTL_STRING_FREE_WITH_CMEMORY
    CMemory::Free(mCow);
#else
    Alloc::deallocate(mCow);
#endif
  }
}

template < typename _CharTp, typename Traits, typename Alloc >
void basic_string< _CharTp, Traits, Alloc >::internal_prepare_to_write(int len, bool preserve) {
  const int required = len + 1;
  if (mCow == nullptr || mCow->mRefCount != 1 || mCow->mCapacity < required) {
    int capacity;
    if (mCow) {
      capacity = mCow->mCapacity < 4 ? 4 : mCow->mCapacity;
      while (capacity < required) {
        capacity *= 2;
      }
    } else {
      capacity = required;
    }

    uchar* allocation;
    Alloc::allocate(allocation, sizeof(control) + sizeof(_CharTp) * capacity);
    control* newControl = reinterpret_cast< control* >(allocation);
    newControl->mCapacity = capacity;
    newControl->mRefCount = 1;
    _CharTp* const newData = reinterpret_cast< _CharTp* >(newControl + 1);
    if (preserve) {
      Traits::copy(newData, mPtr, length());
      Traits::assign(newData[length()], Traits::eos());
    }
    internal_dereference();
    mCow = newControl;
    mPtr = newData;
  }
}

template < typename _CharTp, typename Traits, typename Alloc >
void basic_string< _CharTp, Traits, Alloc >::internal_make_space(int pos, int count) {
  if (count == 0) {
    return;
  }

  internal_prepare_to_write(length() + count, true);
  Traits::move(const_cast< _CharTp* >(mPtr + pos + count), mPtr + pos, length() + 1 - pos);
  mSize += count;
}

template < typename _CharTp, typename Traits, typename Alloc >
inline void basic_string< _CharTp, Traits, Alloc >::internal_reference() {
  if (mCow) {
    ++mCow->mRefCount;
  }
}

template < typename _CharTp, typename Traits, typename Alloc >
inline int basic_string< _CharTp, Traits, Alloc >::internal_min(int a, int b) {
  return a > b ? b : a;
}

template class basic_string< char >;
template class basic_string< wchar_t >;
template class basic_string< char, case_insensitive_char_traits< char > >;
template class basic_string< wchar_t, case_insensitive_char_traits< wchar_t > >;

} // namespace rstl
