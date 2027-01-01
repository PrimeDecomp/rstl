#ifndef _RSTL_STRINGEXTRAS
#define _RSTL_STRINGEXTRAS

#include "rstl/RstlVersions.h"
#include "rstl/string.hpp"
#include "rstl/vector.hpp"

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
  static int ConvertToInteger(const rstl::string& str);
  static float ConvertToReal(const rstl::string& str);
#if RSTL_STRING_EXTRAS_ECHOES_API
  static rstl::string TrimString(const rstl::string& str); // Guessed name
  static rstl::string TrimString(const rstl::string& str, const rstl::string& chars); // Guessed name
#endif
  static rstl::string ConvertToANSI(const rstl::wstring& str);
  static rstl::wstring ConvertToUNICODE(const rstl::string& str);
#if RSTL_RETAIL_CORRUPTION
  static rstl::wstring ConvertUTF8ToUNICODE(const rstl::string& str);
#endif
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
