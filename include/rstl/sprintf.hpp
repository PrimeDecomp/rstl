#ifndef _RSTL_SPRINTF
#define _RSTL_SPRINTF

#if !defined(__MWERKS__)
#include <cstdarg>
#include <cstddef>
#include <cstdio>
#endif

#if defined(__MWERKS__)
#define auto_sprintf sprintf
#else

template <std::size_t N>
inline int auto_sprintf(char (&buffer)[N], const char* format, ...) {
    std::va_list args;
    va_start(args, format);
    const int result = std::vsnprintf(buffer, N, format, args);
    va_end(args);
    return result;
}
#endif

#endif // _RSTL_SPRINTF
