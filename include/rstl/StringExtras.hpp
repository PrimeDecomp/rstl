#ifndef _RSTL_STRINGEXTRAS
#define _RSTL_STRINGEXTRAS

#include "rstl/RstlVersions.h"
#include "rstl/string.hpp"
#include "rstl/vector.hpp"

namespace rstl {
template < typename _CharTp, typename Traits, typename Alloc >
basic_string< _CharTp, Traits, Alloc >
basic_string< _CharTp, Traits, Alloc >::substr(int pos, int count) const {
  const pair< const_iterator, const_iterator > range = range_iterator(pos, count);
  return basic_string(range.first, range.second);
}
} // namespace rstl

class CStringExtras {
public:
  static int IndexOfSubstring(const rstl::string&, const rstl::string&);
  static int CompareCaseInsensitive(const rstl::string&, const rstl::string&);
  static char ConvertToUpperCase(const char c);
#if RSTL_STRING_EXTRAS_PROTO_API
  static char ConvertToLowerCase(char c);  // Guessed name
#else
  static int ConvertToLowerCase(int c);
#endif
  static rstl::string ConvertToLowerCase(const rstl::string& str);
  static rstl::string CreatePrefix(const rstl::string& str, int count);
  static rstl::string CreateFromInteger(int v);
  static rstl::string CreateFromReal(float v, int precision);
#if RSTL_STRING_EXTRAS_PROTO_API
  static int ConvertToInteger(const rstl::string& str);  // Guessed name
#endif
#if RSTL_STRING_EXTRAS_ECHOES_API
  static float ConvertToReal(const rstl::string& str);   // Guessed name
  static rstl::string TrimString(const rstl::string& str); // Guessed name
  static rstl::string TrimString(const rstl::string& str, const rstl::string& chars); // Guessed name
#endif
  static rstl::string ConvertToANSI(const rstl::wstring& str);
  static rstl::wstring ConvertToUNICODE(const rstl::string& str);
  static rstl::string ReadString(CInputStream& in);
  static rstl::string Format(const char* fmt, ...);  // Guessed name
  static rstl::vector< rstl::string > TokenizeString(const rstl::string&, const char*, int);
};

#if RSTL_STRING_EXTRAS_PROTO_API
class CFactoryFnReturn;
class CVParamTransfer;
class SObjectTag;
namespace rstl {
template < typename T >
class auto_ptr;
}

// Guessed name
CFactoryFnReturn FStringListFactory(const SObjectTag&, const rstl::auto_ptr< uchar >&, int,
                                  const CVParamTransfer&);
#endif

#endif // _RSTL_STRINGEXTRAS
