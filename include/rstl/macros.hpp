#ifndef _RSTL_MACROS
#define _RSTL_MACROS

// Compiler helpers RSTL and Kyoto use. A game or SDK header may define the same macros; these only
// fill in the ones it leaves out.

#define ALIGN_UP(x, a) (((x) + (a - 1)) & ~(a - 1))

#ifndef AUTO
#if (defined(__cplusplus) && __cplusplus >= 201103L) || defined(__clang__)
// Use C++11 auto keyword
#define AUTO(name, val) auto name = val
#define AUTO_REF(name, val) auto& name = val
#define AUTO_CONST_REF(name, val) const auto& name = val
#else
// Use __typeof__ extension
#define AUTO(name, val) __typeof__(val) name = val
#define AUTO_REF(name, val) __typeof__(val)& name = val
#define AUTO_CONST_REF(name, val) const __typeof__(val)& name = val
#endif
#endif

#ifndef ATTRIBUTE_ALIGN
#if defined(__MWERKS__) || defined(__GNUC__)
#define ATTRIBUTE_ALIGN(num) __attribute__((aligned(num)))
#elif defined(_MSC_VER)
#define ATTRIBUTE_ALIGN(num) __declspec(align(num))
#else
#error unknown compiler
#endif
#endif

#ifndef ATTRIBUTE_ALIGN_DECL
// Older CodeWarrior versions require the alignment attribute after the declarator.
#if defined(__MWERKS__)
#define ATTRIBUTE_ALIGN_DECL(num, decl) decl ATTRIBUTE_ALIGN(num)
#else
#define ATTRIBUTE_ALIGN_DECL(num, decl) ATTRIBUTE_ALIGN(num) decl
#endif
#endif

#ifndef ALIGNAS
// MWCC 1.3.2 rejects template-dependent alignment attributes. Keep its original
// layouts, and enforce the stored type's alignment on modern compilers. Clang targeting
// GameCube (CodeWarrior ABI) must match the original layouts as well.
#if defined(__MWERKS__) || defined(CLANGD) || defined(__powerpc__)
#define ALIGNAS(N)
#else
#define ALIGNAS(N) alignas(N)
#endif
#endif // ALIGNAS

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(arr) static_cast< int >(sizeof(arr) / sizeof(arr[0]))
#endif // ARRAY_SIZE

#endif // _RSTL_MACROS
