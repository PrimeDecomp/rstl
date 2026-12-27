#ifndef _RSTL_RESERVED_VECTOR
#define _RSTL_RESERVED_VECTOR

#include "rstl/RstlVersions.h"
#include "rstl/macros.hpp"

#include "rstl/types.h"

#include "rstl/construct.hpp"
#include "rstl/pointer_iterator.hpp"
#include "rstl/type_traits.hpp"

class CInputStream;
class COutputStream;

namespace rstl {
#if RSTL_RESERVED_VECTOR_TRAITS
// Scalar fill and destruction behavior recovered from Trilogy's input filters.
template < typename T, bool IsEnum >
struct reserved_vector_fill_param {
  typedef const T& type;
};

// Enumerations are passed by value, like the other scalars.
template < typename T >
struct reserved_vector_fill_param< T, true > {
  typedef T type;
};

template < typename T >
struct reserved_vector_traits {
  typedef typename reserved_vector_fill_param< T, is_enum< T >::value >::type fill_type;
  typedef const T& push_type;
  enum { trivial_destructor = false };
  static void fill(T* dest, int count, const T& value) { uninitialized_fill_n(dest, count, value); }
};

template <>
struct reserved_vector_traits< bool > {
  typedef bool fill_type;
  typedef bool push_type;
  enum { trivial_destructor = true };
  static void fill(bool* dest, int count, bool value) {
    for (int i = 0; i < count; ++i, ++dest) {
      *dest = value;
    }
  }
};

template <>
struct reserved_vector_traits< uchar > {
  typedef uchar fill_type;
  typedef const uchar& push_type;
  enum { trivial_destructor = true };
  static void fill(uchar* dest, int count, uchar value) {
    for (int i = 0; i < count; ++i, ++dest) {
      *dest = value;
    }
  }
};

#if RSTL_RESERVED_VECTOR_INT_FILLS
template <>
struct reserved_vector_traits< int > {
  typedef int fill_type;
  typedef int push_type;
  enum { trivial_destructor = true };
  static void fill(int* dest, int count, int value) {
    for (int i = 0; i < count; ++i) {
      dest[i] = value;
    }
  }
};

// The PC SDK defines u32 as uint32_t, covered by the uint specialization below.
#if !defined(TARGET_PC)
template <>
struct reserved_vector_traits< u32 > {
  typedef u32 fill_type;
  typedef u32 push_type;
  enum { trivial_destructor = true };
  static void fill(u32* dest, int count, u32 value) {
    for (int i = 0; i < count; ++i) {
      dest[i] = value;
    }
  }
};
#endif

template <>
struct reserved_vector_traits< ushort > {
  typedef ushort fill_type;
  typedef ushort push_type;
  enum { trivial_destructor = true };
  static void fill(ushort* dest, int count, ushort value) {
    for (int i = 0; i < count; ++i) {
      dest[i] = value;
    }
  }
};

template <>
struct reserved_vector_traits< short > {
  typedef short fill_type;
  typedef short push_type;
  enum { trivial_destructor = true };
  static void fill(short* dest, int count, short value) {
    for (int i = 0; i < count; ++i) {
      dest[i] = value;
    }
  }
};

template <>
struct reserved_vector_traits< uint > {
  typedef uint fill_type;
  typedef uint push_type;
  enum { trivial_destructor = true };
  static void fill(uint* dest, int count, uint value) {
    for (int i = 0; i < count; ++i) {
      dest[i] = value;
    }
  }
};
#endif

template <>
struct reserved_vector_traits< float > {
  typedef float fill_type;
  typedef float push_type;
  enum { trivial_destructor = true };
  static void fill(float* dest, int count, float value) {
    for (int i = 0; i < count; ++i) {
      dest[i] = value;
    }
  }
};
#endif

#if RSTL_RESERVED_VECTOR_POLICY_COPY
// Guessed copy policy name.
template < typename T >
struct reserved_vector_copy_policy {
  enum { placement = use_assignment_for_construction< T >::value && !is_scalar_type< T >::value };
};

template <>
struct reserved_vector_copy_policy< unsigned long > {
  enum { placement = false };
};

// Guessed name.
template < typename T >
static inline T* uninitialized_construct_n(const T* src, int n, T* dest) {
  RSTL_PRECONDITION(n >= 0);
  const T* it = src;
  T* cur = dest;
  for (int remaining = n; remaining != 0; --remaining, ++it, ++cur) {
    construction_policy< T, false >::construct(cur, *it);
  }
  return cur;
}

// Guessed name.
template < typename T >
static inline T* uninitialized_construct(const T* first, const T* last, T* dest) {
  T* out = dest;
  const T* cur = first;
  for (; cur != last; ++cur, ++out) {
    construction_policy< T, false >::construct(out, *cur);
  }
  return out;
}
#endif

template < typename T, int N >
class reserved_vector {
  int mCount;
#if RSTL_RESERVED_VECTOR_ALIGNED_DATA
  ALIGNAS(T) uchar mData[N * sizeof(T)];
#else
  uchar mData[N * sizeof(T)];
#endif

public:
  // typedef pointer_iterator< T, reserved_vector< T, N >, void > iterator;
  // typedef const_pointer_iterator< T, reserved_vector< T, N >, void > const_iterator;
  typedef T* iterator;
  typedef const T* const_iterator;
  typedef T value_type;

  inline iterator begin() { return iterator(data()); }
  inline const_iterator begin() const { return const_iterator(data()); }
  inline iterator end() { return iterator(data() + mCount); }
  inline const_iterator end() const { return const_iterator(data() + mCount); }

  reserved_vector() : mCount(0) {}
#if RSTL_RESERVED_VECTOR_COUNT_CTOR
  explicit reserved_vector(int count) : mCount(count) {
    int i;
    T* dest = data();
    for (i = 0; i < count; ++i, ++dest) {
      new (dest) T;
    }
  }
#endif
#if RSTL_SCALAR_TRAITS
  explicit reserved_vector(typename reserved_vector_traits< T >::fill_type value) : mCount(N) {
    reserved_vector_traits< T >::fill(data(), N, value);
  }
  explicit reserved_vector(int count, typename reserved_vector_traits< T >::fill_type value)
  : mCount(count) {
    reserved_vector_traits< T >::fill(data(), count, value);
  };
#else
  explicit reserved_vector(typename type_traits< T >::reserved_vector_fill_type value) : mCount(N) {
    uninitialized_fill_n(data(), N, value);
  }
  explicit reserved_vector(int count, typename type_traits< T >::reserved_vector_fill_type value)
  : mCount(count) {
#if !RSTL_PRECONDITION_MACRO
    RS_ASSERT(count <= N, "rstl precondition");
#endif
#if RSTL_RESERVED_VECTOR_PROTO_PRECONDITIONS
    RSTL_PRECONDITION(count <= N);
#endif
    T* dest = data();
    uninitialized_fill_n(dest, count, value);
  };
#endif
  reserved_vector(const reserved_vector& other) : mCount(other.mCount) {
#if RSTL_RESERVED_VECTOR_POLICY_COPY
    if (reserved_vector_copy_policy< T >::placement) {
      uninitialized_construct_n(other.data(), mCount, data());
    } else {
      uninitialized_copy_n(other.data(), mCount, data());
    }
#else
#if RSTL_PRECONDITION_MACRO
    RSTL_PRECONDITION(mCount >= 0);
#endif
#if RSTL_RESERVED_VECTOR_RAW_COPY
    uninitialized_copy_n(other.data(), mCount, data());
#else
    uninitialized_copy_n(const_iterator(other.data()), mCount, begin());
#endif
#endif
  }
  reserved_vector(const T* first, const T* last) : mCount(0) {
    mCount = last - first;
    uninitialized_copy(first, last, data());
  }
  reserved_vector(CInputStream& in);

#if RSTL_RESERVED_VECTOR_OUT_OF_CLASS
  reserved_vector& operator=(const reserved_vector& other);

  void clear() {
    destroy_elements();
    mCount = 0;
  }

  ~reserved_vector() { destroy_elements(); }

  void push_back(const T& in) {
    if (reserved_vector_push_policy< T >::value) {
      reserved_vector_push_policy< T >::construct_element(data() + mCount, in);
    } else {
      construct(data() + mCount, in);
    }
    ++mCount;
  }

  void pop_back() {
    destroy(end() - 1);
    --mCount;
  }
#else
  reserved_vector& operator=(const reserved_vector& other) {
    if (this == &other) {
      return *this;
    }
#if RSTL_RESERVED_VECTOR_POLICY_COPY
    destroy_elements();
#elif RSTL_SCALAR_TRAITS
    if (!reserved_vector_traits< T >::trivial_destructor) {
      T* ptr = data();
      for (int i = 0; i < mCount; ++i) {
        destroy(&ptr[i]);
      }
    }
#else
    clear();
#endif
#if RSTL_RESERVED_VECTOR_POLICY_COPY
    if (reserved_vector_copy_policy< T >::placement) {
      uninitialized_construct(other.data(), other.data() + other.size(), data());
    } else {
      uninitialized_copy(other.data(), other.data() + other.size(), data());
    }
#else
    uninitialized_copy(other.data(), other.data() + other.size(), data());
#endif
    mCount = other.mCount;
    return *this;
  }

  void clear() {
    RSTL_PRECONDITION(mCount <= N);
#if RSTL_RESERVED_VECTOR_TRAITS
    if (!reserved_vector_traits< T >::trivial_destructor) {
#endif
      T* ptr = data();
      for (int i = 0; i < mCount; ++i) {
        destroy(&ptr[i]);
      }
#if RSTL_RESERVED_VECTOR_TRAITS
    }
#endif
    mCount = 0;
  }

  ~reserved_vector() {
#if RSTL_RESERVED_VECTOR_DTOR_HELPER
    destroy_elements();
#elif RSTL_RESERVED_VECTOR_TRAITS
    if (!reserved_vector_traits< T >::trivial_destructor) {
      T* ptr = data();
      for (int i = 0; i < mCount; ++i) {
        destroy(&ptr[i]);
      }
    }
#else
    clear();
#endif
  }

#if RSTL_SCALAR_TRAITS
  void push_back(typename reserved_vector_traits< T >::push_type in) {
#else
  void push_back(const T& in) {
#endif
    RSTL_PRECONDITION(mCount < N);
    if (reserved_vector_push_policy< T >::value) {
      reserved_vector_push_policy< T >::construct_element(data() + mCount, in);
    } else {
      construct(data() + mCount, in);
    }
    ++mCount;
  }

  void pop_back() {
    destroy(&data()[mCount - 1]);
    --mCount;
  }
#endif

  inline T* data() { return reinterpret_cast< T* >(mData); }
  inline const T* data() const { return reinterpret_cast< const T* >(mData); }
  inline bool empty() const { return size() == 0; }
  inline const int size() const { return mCount; }
  inline int capacity() const { return N; }
  // Guessed name. Sets the count without constructing elements; the caller writes them
  // through data().
  inline void set_size(int count) { mCount = count; }
  inline T& front() { return data()[0]; }
  inline const T& front() const { return data()[0]; }
  inline T& back() { return at(mCount - 1); }
  inline const T& back() const { return at(mCount - 1); }
#if RSTL_INDEX_PRECONDITION
  inline T& operator[](int idx) {
    RSTL_PRECONDITION(idx >= 0 && idx < mCount);
    return data()[idx];
  }
#else
  inline T& operator[](int idx) { return data()[idx]; }
#endif
#if RSTL_RESERVED_VECTOR_CONST_INDEX_PRECONDITION
  inline const T& operator[](int idx) const {
    RSTL_PRECONDITION(idx >= 0 && idx < mCount);
    return data()[idx];
  }
#else
  inline const T& operator[](int idx) const { return data()[idx]; }
#endif
  inline T& at(int idx) { return data()[idx]; }
  inline const T& at(int idx) const { return data()[idx]; }
  iterator erase(const iterator it) {
    if (it >= begin() && it < end()) {
      for (iterator j = it; j < end() - 1; ++j) {
#if RSTL_RESERVED_VECTOR_ERASE_CONSTRUCT
        destroy(j);
        construct(j, *(j + 1));
#else
        *j = *(j + 1);
#endif
      }
      destroy(end() - 1);
      --mCount;
      return it;
    }
    return end();
  }

  // Guessed name. For scalar storage that the caller fills before reading.
  void resize_uninitialized(int count) { mCount = count; }

#if RSTL_RESERVED_VECTOR_SHRINKING_RESIZE
  void resize(int count, typename type_traits< T >::reserved_vector_fill_type item = T()) {
    RSTL_PRECONDITION(count >= 0);
    RSTL_PRECONDITION(count <= N);
    RSTL_PRECONDITION(mCount <= N);
    if (mCount == count) {
      return;
    }
    if (mCount > count) {
      destroy(begin() + count, end());
    } else {
#if !RSTL_SCALAR_FILL_HELPERS
      using vector_detail::uninitialized_fill_n;
#endif
      uninitialized_fill_n(data() + mCount, count - mCount, item);
    }
    mCount = count;
  }
#else
  void resize(int count, typename type_traits< T >::reserved_vector_fill_type item = T()) {
    if (mCount < count) {
      uninitialized_fill_n(data() + mCount, count - mCount, item);
      mCount = count;
    }
  }
#endif

  void PutTo(COutputStream& out) const;
#if RSTL_RESERVED_VECTOR_OUT_OF_CLASS || RSTL_RESERVED_VECTOR_POLICY_COPY

private:
  void destroy_elements() {
#if RSTL_RESERVED_VECTOR_PROTO_PRECONDITIONS
    RSTL_PRECONDITION(mCount >= 0);
#endif
    if (is_trivially_destructible< T >::value) {
      return;
    }
#if RSTL_RESERVED_VECTOR_DESTROY_INDEXED
    T* ptr = data();
    for (int i = 0; i < mCount; ++i) {
      destroy(static_cast< T* const >(&ptr[i]));
    }
#else
    T* const ptr = data();
    for (int i = 0; i < mCount; i += 1) {
      destroy(ptr + i);
    }
#endif
  }
#endif
};

#if RSTL_RESERVED_VECTOR_OUT_OF_CLASS
#if RSTL_RESERVED_VECTOR_POLICY_COPY
template < typename T >
void construct_reserved_vector_element(void* dest, const T& src); // Guessed name

template < typename T >
inline void construct_reserved_vector_element(void* dest, const T& src) {
  construction_policy< T, false >::construct(dest, src);
}

template < typename T >
static inline T* copy_reserved_vector_elements(const T* first, const T* last, T* out) {
  T* dest = out;
  const T* cur = first;
  for (; cur != last; ++cur, ++dest) {
    construct_reserved_vector_element(dest, *cur);
  }
  return dest;
}
#endif

template < typename T, int N >
#if RSTL_RESERVED_VECTOR_DONT_INLINE_OPTION
#ifndef RSTL_DONT_INLINE_RESERVED_VECTOR
inline
#endif
    reserved_vector< T, N >& reserved_vector< T, N >::operator=(const reserved_vector& other) {
#else
inline reserved_vector< T, N >& reserved_vector< T, N >::operator=(const reserved_vector& other) {
#endif
  if (this != &other) {
    destroy_elements();
#if RSTL_RESERVED_VECTOR_POLICY_COPY
    if (reserved_vector_copy_policy< T >::placement) {
      copy_reserved_vector_elements(other.begin(), other.end(), begin());
    } else {
      uninitialized_copy(other.data(), other.data() + other.size(), data());
    }
#else
    uninitialized_copy(other.data(), other.data() + other.size(), data());
#endif
    mCount = other.mCount;
  }
  return *this;
}
#endif

// template < typename T, int N >
// reserved_vector< T, N >::reserved_vector(int count, const T& value) : x0_count(count) {
//   uninitialized_fill_n(data(), count, value);
// }

#if RSTL_RESERVED_VECTOR_TRAITS
// Registered fixed-storage types retain their explicit construction policy.
template < typename T, int N >
inline typename construction_result<
    use_assignment_for_construction< reserved_vector< T, N > >::value >::type
construct(reserved_vector< T, N >* dest, const reserved_vector< T, N >& src) {
  construction_policy< reserved_vector< T, N >, true >::construct(dest, src);
}
#endif

} // namespace rstl

#endif // _RSTL_RESERVED_VECTOR
