#include "Kyoto/Basics/CBasics.hpp"

#include "rstl/RstlVersions.h"

#include <stdarg.h>
#include <stdio.h>

#if RSTL_KYOTO_STRINGIZE_VA_LIST
char* CBasics::Stringize(const char* fmt, va_list args) {
  static char stringizeBuffer[512 + 1];
  vsnprintf(stringizeBuffer, sizeof(stringizeBuffer) - 1, fmt, args);
  return stringizeBuffer;
}
#endif

char* CBasics::Stringize(const char* fmt, ...) {
  va_list args;
  va_start(args, fmt);
#if RSTL_KYOTO_STRINGIZE_DELEGATES
  char* ret = Stringize(fmt, args);
#else
#if RSTL_VERSION >= RSTL_R32J
  static char stringizeBuffer[512 + 1];
  vsnprintf(stringizeBuffer, sizeof(stringizeBuffer) - 1, fmt, args);
#elif RSTL_KYOTO_STRINGIZE_VSNPRINTF || NONMATCHING
  static char stringizeBuffer[512];
  vsnprintf(stringizeBuffer, sizeof(stringizeBuffer), fmt, args);
#else
  static char stringizeBuffer[512];
  vsprintf(stringizeBuffer, fmt, args);
#endif
  char* ret = stringizeBuffer;
#endif
  va_end(args);
  return ret;
}
