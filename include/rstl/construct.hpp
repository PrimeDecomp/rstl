#ifndef _RSTL_CONSTRUCT
#define _RSTL_CONSTRUCT

#include "rstl/RstlVersions.h"
#include "rstl/iterator.hpp"
#include "rstl/types.h"

#include "Kyoto/Alloc/CMemory.hpp"

#if defined(TARGET_PC) || !RSTL_BITWISE_CONSTRUCTION_TAIL_WORD
#include <string.h>
#endif

// Release rstl keeps its precondition checks as empty statements. They still count
// toward MWCC's inline size limit, which decides where uninitialized_copy is outlined.
#define RSTL_PRECONDITION(cond) ((void)0)

#if RSTL_EXTERN_CONSTRUCT_FUNCTIONS
#define RSTL_CONSTRUCT_DECL
#else
#define RSTL_CONSTRUCT_DECL static
#endif
#define RSTL_CONSTRUCT_INLINE RSTL_CONSTRUCT_DECL inline

// The pointer parameter of `destroy(T*)` is `const` only where the target declares it so; it
// changes how MWCC inlines the callers.
#if RSTL_DESTROY_CONST_PARAM
#define RSTL_DESTROY_PTR(T) T* const
#else
#define RSTL_DESTROY_PTR(T) T*
#endif

#define RSTL_DECLARE_TRIVIALLY_DESTRUCTIBLE(...)                                                   \
  template <>                                                                                      \
  struct is_trivially_destructible< __VA_ARGS__ > {                                                \
    enum { value = true };                                                                         \
  };

  
#define RSTL_DECLARE_ASSIGNMENT_CONSTRUCTION(T)                                                    \
  template <>                                                                                      \
  struct use_assignment_for_construction< T > {                                                    \
    enum { value = true };                                                                         \
  };

// This describes rstl's copy policy, not trivial default construction.
#define RSTL_DECLARE_TRIVIALLY_CONSTRUCTIBLE(T)                                                    \
  RSTL_DECLARE_TRIVIALLY_DESTRUCTIBLE(T)                                                           \
  RSTL_DECLARE_ASSIGNMENT_CONSTRUCTION(T)

#define ECHOES_RSTL_DECLARE_TRIVIALLY_CONSTRUCTIBLE(T)                                             \
  END_ECHOES_NAMESPACE                                                                             \
  namespace rstl {                                                                                 \
  RSTL_DECLARE_TRIVIALLY_DESTRUCTIBLE(ECHOES_NAMESPACE T)                                          \
  RSTL_DECLARE_ASSIGNMENT_CONSTRUCTION(ECHOES_NAMESPACE T)                                         \
  }                                                                                                \
  START_ECHOES_NAMESPACE

namespace rstl {
#if RSTL_RESERVED_VECTOR_TRAITS
// Guessed name. An enum converts to `int` but has no pointers to members.
template < typename T >
struct is_enum {
  typedef char yes;
  struct no {
    char size[2];
  };
  static T& make();
  static yes converts(int);
  static no converts(...);
  template < typename U >
  static yes has_members(int U::*);
  template < typename U >
  static no has_members(...);
  enum {
    value = sizeof(converts(make())) == sizeof(yes) && sizeof(has_members< T >(0)) == sizeof(no)
  };
};
#endif

template < typename T >
struct is_trivially_destructible {
#if RSTL_TRIVIAL_ENUMS
  enum { value = is_enum< T >::value };
#else
  enum { value = false };
#endif
};

#if RSTL_SCALAR_TYPE_TRAITS || RSTL_TRIVIAL_POINTERS
template < typename T >
struct is_trivially_destructible< T* > {
  enum { value = true };
};
#endif

#if RSTL_RANGE_DESTRUCTION_CHECKS
template < typename T >
struct range_destruction_checks { // Guessed name
  enum { value = false };
};
#endif

// Opt in only when assignment implements the required copy behavior. A trivial
// destructor alone does not establish that the type is copyable or assignable.
template < typename T >
struct use_assignment_for_construction {
#if RSTL_TRIVIAL_ENUMS
  enum { value = is_enum< T >::value };
#else
  enum { value = false };
#endif
};

#if RSTL_SCALAR_TYPE_TRAITS
template < typename T >
struct use_assignment_for_construction< T* > {
  enum { value = true };
};
#endif

// Builtin value types that use assignment construction.
template < typename T >
struct is_scalar_type {
#if RSTL_TRIVIAL_ENUMS
  enum { value = is_enum< T >::value };
#else
  enum { value = false };
#endif
};

template < typename T >
struct is_scalar_type< T* > {
  enum { value = true };
};

#define RSTL_DECLARE_SCALAR_TYPE(T)                                                                \
  template <>                                                                                      \
  struct is_scalar_type< T > {                                                                     \
    enum { value = true };                                                                         \
  };

RSTL_DECLARE_SCALAR_TYPE(char)
RSTL_DECLARE_SCALAR_TYPE(signed char)
RSTL_DECLARE_SCALAR_TYPE(uchar)
RSTL_DECLARE_SCALAR_TYPE(bool)
RSTL_DECLARE_SCALAR_TYPE(float)
RSTL_DECLARE_SCALAR_TYPE(int)
RSTL_DECLARE_SCALAR_TYPE(uint)
RSTL_DECLARE_SCALAR_TYPE(short)
RSTL_DECLARE_SCALAR_TYPE(ushort)

#undef RSTL_DECLARE_SCALAR_TYPE

// Guessed name. Enable only explicitly supported construction overloads.
template < bool Enabled >
struct construction_result {};
template <>
struct construction_result< true > {
  typedef void type;
};
template < typename T, bool UseAssignment >
struct construction_policy {
  enum { checks_destination = true };
  static void construct(void* dest, const T& src) {
    new (dest) T(src);
  }
#if RSTL_CONSTRUCT_MUTABLE_OVERLOAD
  // Keep mutable range inputs mutable when selecting the copy constructor.
  static void construct(void* dest, T& src) { new (dest) T(src); }
#endif
};

template < typename T >
struct construction_policy< T, true > {
  enum { checks_destination = false };
  static void construct(void* dest, const T& src) { *static_cast< T* >(dest) = src; }
};

// Bitwise construction copies the object as doubles in an out-of-line routine (one weak
// instance per size), skipping both the copy constructor and the placement-new null check.
template < int N >
void bitwise_copy(void* dest, const void* src);

template < int N >
void bitwise_copy(void* dest, const void* src) {
  for (int i = 0; i < N; ++i) {
    static_cast< double* >(dest)[i] = static_cast< const double* >(src)[i];
  }
}

#if defined(TARGET_PC)
// Copy the object representation, including fields whose type is not double.
#define RSTL_BITWISE_CONSTRUCT(T, dest, src) memcpy(dest, &src, sizeof(T));
#elif RSTL_BITWISE_CONSTRUCTION_TAIL_WORD
// A trailing 4-byte remainder is copied inline after the double-word block.
#define RSTL_BITWISE_CONSTRUCT(T, dest, src)                                                       \
  bitwise_copy< sizeof(T) / sizeof(double) >(dest, &src);                                          \
  if (sizeof(T) % sizeof(double) != 0) {                                                           \
    static_cast< uint* >(dest)[sizeof(T) / sizeof(uint) - 1] =                                     \
        reinterpret_cast< const uint* >(&src)[sizeof(T) / sizeof(uint) - 1];                       \
  }
#else
// A size that is not a whole number of doubles is copied with memcpy instead.
#define RSTL_BITWISE_CONSTRUCT(T, dest, src)                                                       \
  if (sizeof(T) % sizeof(double) != 0) {                                                           \
    memcpy(dest, &src, sizeof(T));                                                                 \
  } else {                                                                                         \
    bitwise_copy< sizeof(T) / sizeof(double) >(dest, &src);                                        \
  }
#endif

#define RSTL_DECLARE_BITWISE_CONSTRUCTION(T)                                                       \
  template <>                                                                                      \
  struct use_assignment_for_construction< T > {                                                    \
    enum { value = true };                                                                         \
  };                                                                                               \
  template <>                                                                                      \
  struct construction_policy< T, true > {                                                          \
    enum { checks_destination = false };                                                           \
    static void construct(void* dest, const T& src) { RSTL_BITWISE_CONSTRUCT(T, dest, src) }       \
  };

#define ECHOES_RSTL_DECLARE_BITWISE_CONSTRUCTION(T)                                                \
  END_ECHOES_NAMESPACE                                                                             \
  namespace rstl {                                                                                 \
  RSTL_DECLARE_TRIVIALLY_DESTRUCTIBLE(ECHOES_NAMESPACE T)                                          \
  RSTL_DECLARE_BITWISE_CONSTRUCTION(ECHOES_NAMESPACE T)                                            \
  }                                                                                                \
  START_ECHOES_NAMESPACE

#if RSTL_TRIVIAL_UINT_DESTRUCTION
RSTL_DECLARE_TRIVIALLY_DESTRUCTIBLE(uint)
#endif

#if RSTL_TRIVIAL_FLOAT_DESTRUCTION
RSTL_DECLARE_TRIVIALLY_DESTRUCTIBLE(float)
#endif

#if RSTL_TRIVIAL_SCALARS
#if !RSTL_SCALAR_TYPE_TRAITS
template < typename T >
struct use_assignment_for_construction< T* > {
  enum { value = true };
};
#endif

RSTL_DECLARE_TRIVIALLY_CONSTRUCTIBLE(char)
RSTL_DECLARE_TRIVIALLY_CONSTRUCTIBLE(signed char)
RSTL_DECLARE_TRIVIALLY_CONSTRUCTIBLE(uchar)
RSTL_DECLARE_TRIVIALLY_CONSTRUCTIBLE(bool)
RSTL_DECLARE_ASSIGNMENT_CONSTRUCTION(float)
RSTL_DECLARE_TRIVIALLY_CONSTRUCTIBLE(int)
RSTL_DECLARE_ASSIGNMENT_CONSTRUCTION(uint)
RSTL_DECLARE_TRIVIALLY_CONSTRUCTIBLE(unsigned long)
RSTL_DECLARE_TRIVIALLY_CONSTRUCTIBLE(short)
RSTL_DECLARE_TRIVIALLY_CONSTRUCTIBLE(ushort)
RSTL_DECLARE_TRIVIALLY_CONSTRUCTIBLE(unsigned long long)
#if RSTL_SCALAR_TYPE_TRAITS
RSTL_DECLARE_TRIVIALLY_CONSTRUCTIBLE(s64)
#endif
#endif

#if RSTL_CONSTRUCT_EXTERN_DECL
template < typename T >
RSTL_CONSTRUCT_DECL void construct(void* dest, const T& src);
#if RSTL_CONSTRUCT_MUTABLE_OVERLOAD
template < typename T >
RSTL_CONSTRUCT_DECL void construct(void* dest, T& src);
#endif
#endif

template < typename T >
RSTL_CONSTRUCT_INLINE void construct(void* dest, const T& src) {
#if RSTL_CONSTRUCTION_POLICY
  typedef construction_policy< T, use_assignment_for_construction< T >::value > policy;
#if !RSTL_CONSTRUCT_MUTABLE_OVERLOAD
  if (policy::checks_destination) {
    RSTL_PRECONDITION(dest != nullptr);
  }
#endif
  policy::construct(dest, src);
#else
  new (dest) T(src);
#endif
}

#if RSTL_CONSTRUCT_MUTABLE_OVERLOAD
template < typename T >
RSTL_CONSTRUCT_INLINE void construct(void* dest, T& src) {
#if RSTL_CONSTRUCTION_POLICY
  construction_policy< T, use_assignment_for_construction< T >::value >::construct(dest, src);
#else
  new (dest) T(src);
#endif
}
#endif

// Direct scalar stores skip policy dispatch so scalar container copies still inline.
#define RSTL_DEFINE_DIRECT_CONSTRUCT(T, Reference)                                                  \
  template <>                                                                                      \
  inline void construct< T >(void* dest, Reference src) { *static_cast< T* >(dest) = src; }

#if RSTL_DIRECT_INT_CONSTRUCT
RSTL_DEFINE_DIRECT_CONSTRUCT(int, const int&)
#endif

#if RSTL_SCALAR_TRAITS && RSTL_PRIME1
RSTL_DEFINE_DIRECT_CONSTRUCT(uint, const uint&)
RSTL_DEFINE_DIRECT_CONSTRUCT(unsigned long, const unsigned long&)
RSTL_DEFINE_DIRECT_CONSTRUCT(unsigned long long, const unsigned long long&)
RSTL_DEFINE_DIRECT_CONSTRUCT(ushort, const ushort&)

template < typename T >
inline void construct(void* dest, T* const& src) {
  *static_cast< T** >(dest) = src;
}

RSTL_DEFINE_DIRECT_CONSTRUCT(bool, const bool&)
RSTL_DEFINE_DIRECT_CONSTRUCT(float, const float&)

#if RSTL_CONSTRUCT_MUTABLE_OVERLOAD
// Mutable range inputs use the same scalar stores without converting to const references.
RSTL_DEFINE_DIRECT_CONSTRUCT(int, int&)
RSTL_DEFINE_DIRECT_CONSTRUCT(uint, uint&)
RSTL_DEFINE_DIRECT_CONSTRUCT(unsigned long, unsigned long&)
RSTL_DEFINE_DIRECT_CONSTRUCT(short, short&)
RSTL_DEFINE_DIRECT_CONSTRUCT(ushort, ushort&)
RSTL_DEFINE_DIRECT_CONSTRUCT(bool, bool&)
RSTL_DEFINE_DIRECT_CONSTRUCT(float, float&)

template < typename T >
inline void construct(void* dest, T*& src) {
  *static_cast< T** >(dest) = src;
}
#endif
#endif

#if !RSTL_PRIME1
RSTL_DEFINE_DIRECT_CONSTRUCT(short, const short&)
#endif

#undef RSTL_DEFINE_DIRECT_CONSTRUCT

// Copies of T assign through `construction_policy< T, true >` even where `construct` would
// otherwise use the null-checked placement new, for the const and (where it exists) the mutable
// reference overload.
#if RSTL_CONSTRUCT_MUTABLE_OVERLOAD
#define RSTL_DECLARE_DIRECT_CONSTRUCTION_MUTABLE(...)                                              \
  template <>                                                                                      \
  inline void construct< __VA_ARGS__ >(void* dest, __VA_ARGS__& src) {                             \
    construction_policy< __VA_ARGS__, true >::construct(dest, src);                                \
  }
#else
#define RSTL_DECLARE_DIRECT_CONSTRUCTION_MUTABLE(...)
#endif
#define RSTL_DECLARE_DIRECT_CONSTRUCTION(...)                                                      \
  template <>                                                                                      \
  inline void construct< __VA_ARGS__ >(void* dest, const __VA_ARGS__& src) {                       \
    construction_policy< __VA_ARGS__, true >::construct(dest, src);                                \
  }                                                                                                \
  RSTL_DECLARE_DIRECT_CONSTRUCTION_MUTABLE(__VA_ARGS__)

// Copies of T call its copy constructor directly, without the construction policy. A matching
// reconstruction: the target inlines these copies where the policy path is too large.
#define RSTL_DECLARE_COPY_CONSTRUCTION(...)                                                        \
  template <>                                                                                      \
  inline void construct< __VA_ARGS__ >(void* dest, const __VA_ARGS__& src) {                       \
    new (dest) __VA_ARGS__(src);                                                                   \
  }

#define ECHOES_RSTL_DECLARE_DIRECT_CONSTRUCTION(T)                                                 \
  END_ECHOES_NAMESPACE                                                                             \
  namespace rstl {                                                                                 \
  RSTL_DECLARE_DIRECT_CONSTRUCTION(ECHOES_NAMESPACE T)                                             \
  }                                                                                                \
  START_ECHOES_NAMESPACE

// Guessed policy name. Vector element assignment is independent of reserved_vector.
template < typename T > struct vector_construction_policy {
  enum { value = false };
  static void construct_element(T* dest, const T& src) { rstl::construct(dest, src); }
  static void construct_element(T* dest, T& src) { rstl::construct(dest, src); }
};

#define RSTL_DECLARE_VECTOR_CONSTRUCTION(...) \
  template <> struct vector_construction_policy< __VA_ARGS__ > { \
    enum { value = true }; \
    static void construct_element(__VA_ARGS__* dest, const __VA_ARGS__& src) { \
      construction_policy< __VA_ARGS__, true >::construct(dest, src); \
    } \
  };

// Guessed policy name. Reallocation, push and whole-container copies are independent.
template < typename T >
struct vector_reserve_construction_policy {
  enum { value = false };
  template < typename It >
  static void copy(It first, It last, T* dest) {
    for (; first != last; ++first, ++dest) {
      construct(dest, *first);
    }
  }
};

template < typename T, typename It >
static inline void copy_constructed_elements(T* dest, It first, It last) {
  for (; first != last; ++first, ++dest) {
    construction_policy< T, true >::construct(dest, *first);
  }
}

#define RSTL_DECLARE_VECTOR_RESERVE_CONSTRUCTION(...) \
  template <> struct vector_reserve_construction_policy< __VA_ARGS__ > { \
    enum { value = true }; \
    template < typename It > \
    static void copy(It first, It last, __VA_ARGS__* dest) { \
      copy_constructed_elements(dest, first, last); \
    } \
  };

// Guessed policy name. Assignment can select a vector-specific element copy.
template < typename T >
struct vector_assignment_construction_policy : vector_reserve_construction_policy< T > {
  enum { value = false };
};

#define RSTL_DECLARE_VECTOR_ASSIGNMENT_CONSTRUCTION(...) \
  template <> struct vector_assignment_construction_policy< __VA_ARGS__ > \
      : vector_reserve_construction_policy< __VA_ARGS__ > {};

// Guessed policy name. Whole-container copies retain the generic construct path.
template < typename T >
struct reserved_vector_push_policy {
  enum { value = false };
  static void construct_element(T* dest, const T& src) { construct(dest, src); }
};

#define RSTL_DECLARE_RESERVED_VECTOR_PUSH_CONSTRUCTION(T)                                          \
  template <>                                                                                      \
  struct reserved_vector_push_policy< T > {                                                        \
    enum { value = true };                                                                         \
    static void construct_element(T* dest, const T& src) {                                         \
      construction_policy< T, true >::construct(dest, src);                                        \
    }                                                                                              \
  };

#define ECHOES_RSTL_DECLARE_RESERVED_VECTOR_PUSH_CONSTRUCTION(T)                                   \
  END_ECHOES_NAMESPACE                                                                             \
  namespace rstl {                                                                                 \
  RSTL_DECLARE_RESERVED_VECTOR_PUSH_CONSTRUCTION(ECHOES_NAMESPACE T)                               \
  }                                                                                                \
  START_ECHOES_NAMESPACE

// Guessed policy name. Constructing a value does not establish whole-container copy policy.
template < typename T >
struct optional_object_value_policy {
  enum { value = false, use_for_copy = false };
  static void construct_element(void* dest, const T& src) { construct(dest, src); }
};

#define RSTL_DECLARE_OPTIONAL_VALUE_CONSTRUCTION(T)                                                \
  template <>                                                                                      \
  struct optional_object_value_policy< T > {                                                       \
    enum { value = true, use_for_copy = false };                                                 \
    static void construct_element(void* dest, const T& src) {                                      \
      construction_policy< T, true >::construct(dest, src);                                        \
    }                                                                                              \
  };

#define ECHOES_RSTL_DECLARE_OPTIONAL_VALUE_CONSTRUCTION(T)                                         \
  END_ECHOES_NAMESPACE                                                                             \
  namespace rstl {                                                                                 \
  RSTL_DECLARE_OPTIONAL_VALUE_CONSTRUCTION(ECHOES_NAMESPACE T)                                     \
  }                                                                                                \
  START_ECHOES_NAMESPACE

#if RSTL_DESTROY_VIA_IMPL
#if RSTL_DESTROY_IMPL_EXTERN_DECL
template < typename T >
void destroy_impl(T* in);

template < typename It >
void destroy_impl(It begin, It end);
#endif

template < typename T >
RSTL_CONSTRUCT_INLINE void destroy_impl(T* in) {
  RSTL_PRECONDITION(in != nullptr);
  if (is_trivially_destructible< T >::value) {
    return;
  }
  in->~T();
}

template < typename T >
RSTL_CONSTRUCT_INLINE void destroy(RSTL_DESTROY_PTR(T) in) {
  destroy_impl(in);
}

template < typename It >
RSTL_CONSTRUCT_INLINE void destroy(It begin, It end);

template < typename It >
RSTL_CONSTRUCT_INLINE void destroy_impl(It begin, It end) {
  RSTL_PRECONDITION(begin <= end);
  if (is_trivially_destructible< typename iterator_traits< It >::value_type >::value) {
    return;
  }
  It cur = begin;
  for (; cur != end; ++cur) {
    destroy(&*cur);
  }
}

template < typename It >
RSTL_CONSTRUCT_INLINE void destroy(It begin, It end) {
  destroy_impl(begin, end);
}
#else
template < typename T >
struct destruction_policy { // Guessed name
  static void destroy(RSTL_DESTROY_PTR(T) in) {
    RSTL_PRECONDITION(in != nullptr);
    if (is_trivially_destructible< T >::value) {
      return;
    }
    in->~T();
  }
};

template < typename T >
RSTL_CONSTRUCT_INLINE void destroy(RSTL_DESTROY_PTR(T) in) {
#if RSTL_CONSTRUCTION_POLICY
  destruction_policy< T >::destroy(in);
#else
#if RSTL_DESTROY_PRECONDITION
  RSTL_PRECONDITION(in != nullptr);
#endif
  in->~T();
#endif
}

// Guessed policy name. Preserve the range helper while selecting its initial guard.
template < typename It >
struct range_destruction_policy {
  enum { guard = true };
};

// Declared before the range overloads that call it. Where the construct functions are
// external, leaving `inline` off this declaration makes out-of-line copies weak, so
// translation units share one copy.
template < typename It >
#if RSTL_PRIME1
RSTL_CONSTRUCT_INLINE void destroy_impl(It begin, It end) {
  if (is_trivially_destructible< typename iterator_traits< It >::value_type >::value) {
    return;
  }
  It cur = begin;
  for (; cur != end; ++cur) {
    destroy(&*cur);
  }
}
#else
RSTL_CONSTRUCT_DECL void destroy_impl(It begin, It end);
#endif

template < typename It >
RSTL_CONSTRUCT_INLINE void destroy(It begin, It end) {
#if RSTL_RANGE_PRECONDITIONS && !RSTL_DESTROY_RANGE_GUARD
  destroy_impl(begin, end);
#else
  if (is_trivially_destructible< typename iterator_traits< It >::value_type >::value) {
    return;
  }
  It cur = begin;
#if RSTL_DESTROY_RANGE_GUARD
  if (!range_destruction_policy< It >::guard || begin != end)
#endif
    for (; cur != end; ++cur) {
      destroy(&*cur);
    }
#endif
}

// Ranges of these iterators are destroyed without the initial empty-range guard.
#define RSTL_DECLARE_UNGUARDED_RANGE_DESTRUCTION(...)                                              \
  template <>                                                                                      \
  struct range_destruction_policy< __VA_ARGS__ > {                                                  \
    enum { guard = false };                                                                        \
  };

#if RSTL_POINTER_RANGE_OVERLOADS
// Unlike iterator ranges, pointer ranges skip the precondition check and the guard.
template < typename T >
RSTL_CONSTRUCT_INLINE void destroy(T* begin, T* end) {
  destroy_impl(begin, end);
}
#endif

#if !RSTL_PRIME1
template < typename It >
struct range_uses_pointers { enum { value = false }; };

template < typename T >
struct range_uses_pointers< T* > { enum { value = true }; };

template < typename It >
RSTL_CONSTRUCT_INLINE void destroy_impl(It begin, It end) {
#if RSTL_RANGE_PRECONDITIONS
  if (!range_uses_pointers< It >::value) {
    RSTL_PRECONDITION(begin <= end);
  }
#endif
#if RSTL_RANGE_DESTRUCTION_CHECKS
  if (range_destruction_checks< typename iterator_traits< It >::value_type >::value) {
    // Retain the two release statements; the original checks are unknown.
    ((void)0);
    ((void)0);
  }
#endif
  if (is_trivially_destructible< typename iterator_traits< It >::value_type >::value) {
    return;
  }
  It cur = begin;
  for (; cur != end; ++cur) {
    if (range_uses_pointers< It >::value) {
      destroy(static_cast< typename iterator_traits< It >::value_type* const >(&*cur));
    } else {
      destroy(&*cur);
    }
  }
}
#endif
#endif

#if RSTL_DESTROY_CONST_ITEM
// Guessed name
template < typename T >
RSTL_CONSTRUCT_INLINE void destroy_item(T* const in) {
  destroy_impl(in);
}

// Raw-pointer ranges of this type destroy each item through a `T* const`.
#define RSTL_DECLARE_CONST_ITEM_DESTRUCTION(T)                                                     \
  template <>                                                                                      \
  inline void destroy_impl(T* begin, T* end) {                                                     \
    for (T* it = begin; it != end; ++it) {                                                         \
      destroy_item(it);                                                                            \
    }                                                                                              \
  }
#else
#define RSTL_DECLARE_CONST_ITEM_DESTRUCTION(T)
#endif

template < typename It, typename T >
static inline T uninitialized_copy(It begin, It end, T out) {
#if RSTL_RANGE_PRECONDITIONS
  RSTL_PRECONDITION(begin <= end);
#endif
  RSTL_PRECONDITION(begin == end || out != nullptr);
  T tmp = out;
  It cur = begin;
#if RSTL_PREINCREMENT_COPY_LOOPS
  for (; cur != end; ++cur, ++tmp) {
#else
  for (; cur != end; tmp += 1, ++cur) {
#endif
    construct(tmp, *cur);
  }

  return tmp;
}

#if RSTL_RANGE_PRECONDITIONS
template < typename S, typename T >
static inline T uninitialized_copy(S* begin, S* end, T out) {
#if RSTL_POINTER_COPY_PRECONDITION
  RSTL_PRECONDITION(begin <= end);
#endif
  T tmp = out;
  S* cur = begin;
  for (; cur != end; ++cur, ++tmp) {
    construct(tmp, *cur);
  }

  return tmp;
}
#endif

// Match the scalar-assignment path already selected by construct(float).
#if RSTL_TRIVIAL_SCALARS && !RSTL_SCALAR_TRAITS
inline float* uninitialized_copy_n(float* src, int n, float* dest) {
  float* cur = dest;
  for (int remaining = n; remaining != 0; --remaining, ++src, ++cur) {
    *cur = *src;
  }
  return cur;
}
#endif

#if RSTL_COUNTED_COPY_N_LOOP && RSTL_COPY_N_CONST_SOURCE
inline uchar* uninitialized_copy_n(const uchar* src, int n, uchar* dest) {
  uchar* cur = dest;
  for (int remaining = n; remaining != 0; --remaining, ++src, ++cur) {
    *cur = *src;
  }
  return cur;
}
#endif

// Keep the source iterator type while selecting the required construction overload.
template < typename S, typename D >
static inline D uninitialized_copy_n(S src, int n, D dest) {
#if RSTL_COPY_N_PRECONDITION
  RSTL_PRECONDITION(n >= 0);
#endif
  S it = src;
  D cur = dest;
#if RSTL_COUNTED_COPY_N_LOOP
  for (int remaining = n; remaining != 0; --remaining, ++it, ++cur) {
#elif RSTL_PREINCREMENT_COPY_LOOPS
  for (int i = 0; i != n; ++it, ++i, ++cur) {
#else
  for (int i = 0; i < n; ++cur, ++i, ++it) {
#endif
#if RSTL_COPY_N_CONST_SOURCE
    construct(&*cur, static_cast< const typename iterator_traits< S >::value_type& >(*it));
#else
    construct(&*cur, *it);
#endif
  }

  return cur;
}

#if RSTL_POINTER_FILL_OVERLOAD
template < typename T >
static inline void uninitialized_fill_n(T** dest, int n, T* const& value) {
  T** cur = dest;
  for (int i = 0; i < n; ++i, ++cur) {
    *cur = value;
  }
}
#endif

#if RSTL_SCALAR_FILL_HELPERS || RSTL_BYTE_FILL_VALUE
// Builtin values are filled by value with plain assignment.
#define RSTL_FILL_BY_VALUE(T)                                                                        static inline void uninitialized_fill_n(T* dest, int n, T value) {                                   for (int i = 0; i < n; ++i, ++dest) {                                                                *dest = value;                                                                                   }                                                                                                }
RSTL_FILL_BY_VALUE(signed char)
#if !RSTL_SCALAR_FILL_HELPERS
RSTL_FILL_BY_VALUE(char)
#endif
#if RSTL_BYTE_FILL_VALUE
inline void construct(void* dest, unsigned char src) { *static_cast< unsigned char* >(dest) = src; }
#endif
namespace vector_detail {
#if RSTL_BYTE_FILL_VALUE
static inline void uninitialized_fill_n(unsigned char* dest, int n, unsigned char value) {
  unsigned char* cur = dest;
  for (int i = 0; i < n; ++i, ++cur) {
    construct(cur, value);
  }
}
#else
RSTL_FILL_BY_VALUE(unsigned char)
#endif
} // namespace vector_detail
#if RSTL_SCALAR_FILL_HELPERS
using vector_detail::uninitialized_fill_n;
RSTL_FILL_BY_VALUE(bool)
RSTL_FILL_BY_VALUE(char)
RSTL_FILL_BY_VALUE(short)
RSTL_FILL_BY_VALUE(unsigned short)
RSTL_FILL_BY_VALUE(int)
RSTL_FILL_BY_VALUE(unsigned int)
RSTL_FILL_BY_VALUE(long)
RSTL_FILL_BY_VALUE(unsigned long)
RSTL_FILL_BY_VALUE(float)
RSTL_FILL_BY_VALUE(double)
#endif
#undef RSTL_FILL_BY_VALUE
#endif

template < typename D, typename S >
#if RSTL_COUNTED_FILL_LOOPS
static inline void uninitialized_fill_n(D cur, int n, const S& value) {
#else
static inline void uninitialized_fill_n(D dest, int n, const S& value) {
  D cur = dest;
#endif
  for (int i = 0; i < n; ++i, ++cur) {
#if RSTL_FILL_USES_CONSTRUCT || RSTL_RESERVED_VECTOR_TRAITS
    construct(&*cur, value);
#elif RSTL_FILL_DIRECT_PLACEMENT
    new (&*cur) S(value);
#else
    void* ptr = &*cur;
    new (ptr) S(value);
#endif
  }
}

#if !RSTL_SCALAR_FILL_HELPERS
namespace vector_detail {
using rstl::uninitialized_fill_n;
} // namespace vector_detail
#endif
} // namespace rstl

#endif // _RSTL_CONSTRUCT
