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

#ifndef RS_EXPORT
#if defined(__MWERKS__) || defined(_WIN32)
#define RS_EXPORT __declspec(dllexport)
#elif defined(__GNUC__) || defined(__clang__)
#define RS_EXPORT __attribute__((visibility("default")))
#else
#define RS_EXPORT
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
// layouts, and enforce the stored type's alignment on modern compilers.
#if defined(__MWERKS__) || defined(CLANGD)
#define ALIGNAS(N)
#else
#define ALIGNAS(N) alignas(N)
#endif
#endif // ALIGNAS

#ifndef RS_NOINLINE
// Function declaration decorator: calls inside the function are never inlined. Only the Wii
// compilers (__MWERKS__ 0x4200 and later) have the attribute; elsewhere it expands to nothing.
#if defined(__MWERKS__) && __MWERKS__ >= 0x4200
#define RS_NOINLINE __attribute__((noinlining))
#else
#define RS_NOINLINE
#endif
#endif // RS_NOINLINE

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(arr) static_cast< int >(sizeof(arr) / sizeof(arr[0]))
#endif // ARRAY_SIZE

#endif // _RSTL_MACROS
