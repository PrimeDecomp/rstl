#include "rstl/RstlVersions.h"
#if RSTL_STRING_EXTRAS_PROTO_API
#define RS_TTOKEN_FILE "TToken.H"
#endif
#include "rstl/StringExtras.hpp"
#include "rstl/math.hpp"
#include "rstl/sprintf.hpp"

#include "Kyoto/Alloc/CMemory.hpp"
#include "Kyoto/Basics/CCast.hpp"
#if RSTL_STRING_LIST_FACTORY
#include "Kyoto/CFactoryMgr.hpp"
#endif
#include "Kyoto/Streams/CInputStream.hpp"
#if RSTL_STRING_EXTRAS_PROTO_API
#include "Kyoto/Alloc/Assert.hpp"
#include "Kyoto/Streams/CMemoryInStream.hpp"
#endif

#if RSTL_STRING_CREATE_FROM_REAL
#include <stdio.h>
#endif
#include <string.h>

int CStringExtras::IndexOfSubstring(const rstl::string& left, const rstl::string& right) {
  int rightSize = right.length();
  if (rightSize == 0) {
    return 0;
  }
  int leftSize = left.length();
  if (leftSize == 0) {
    return -1;
  }

  for (int i = 0; i < (leftSize - rightSize) + 1; ++i) {
    int j = 0;
    for (; j < rightSize; ++j) {
      const int index = i + j;
#if !RSTL_STRING_EXTRAS_AT_ACCESS
      if (ConvertToUpperCase(right[j]) != ConvertToUpperCase(left[index])) {
#else
      const int leftUpper = ConvertToUpperCase(left.at(index));
      const int rightUpper = ConvertToUpperCase(right.at(j));
      if (rightUpper != leftUpper) {
#endif
        break;
      }
    }
    if (j == rightSize) {
      return i;
    }
  }
  return -1;
}

int CStringExtras::CompareCaseInsensitive(const rstl::string& left, const rstl::string& right) {
#if !RSTL_STRING_EXTRAS_AT_ACCESS
  int leftLength = left.length();
#endif
  int rightLength = right.length();
#if RSTL_STRING_EXTRAS_AT_ACCESS
  int leftLength = left.length();
#endif
  int commonLength = rstl::min_val(leftLength, rightLength);

  for (int idx = 0; idx < commonLength; ++idx) {
#if !RSTL_STRING_EXTRAS_AT_ACCESS
    if (ConvertToUpperCase(left[idx]) < ConvertToUpperCase(right[idx])) {
#else
    int rightUpper = ConvertToUpperCase(right.at(idx));
    if (ConvertToUpperCase(left.at(idx)) < rightUpper) {
#endif
      return -1;
    }

#if !RSTL_STRING_EXTRAS_AT_ACCESS
    if (ConvertToUpperCase(left[idx]) > ConvertToUpperCase(right[idx])) {
#else
    rightUpper = ConvertToUpperCase(right.at(idx));
    if (ConvertToUpperCase(left.at(idx)) > rightUpper) {
#endif
      return 1;
    }
  }
  if (leftLength < rightLength) {
    return -1;
  } else if (leftLength > rightLength) {
    return 1;
  } else {
    return 0;
  }
}

rstl::string CStringExtras::ConvertToLowerCase(const rstl::string& str) {
  rstl::string ret(str);
  for (int i = 0; i < ret.length(); ++i) {
#if RSTL_STRING_EXTRAS_PROTO_API
    char& c = ret[i];
    c = ConvertToLowerCase(c);
#else
    const unsigned char& c = reinterpret_cast< const unsigned char* >(ret.data())[i];
    ret.reserve(ret.length());
    char& out = const_cast< char* >(ret.data())[i];
    out = ConvertToLowerCase(c);
#endif
  }
  return ret;
}

rstl::string CStringExtras::CreatePrefix(const rstl::string& str, int count) {
  const char* data = str.data();
  if (str.length() < count) {
    count = str.length();
  }
  return rstl::string(data, count);
}

char CStringExtras::ConvertToUpperCase(char c) {
  if (c >= CCast::ToChar('a') && c <= CCast::ToChar('z')) {
    return (c - CCast::ToChar(' ')) & 0xFF;
  }

  return c;
}

#if RSTL_STRING_EXTRAS_PROTO_API
typedef char CStringExtrasLowerChar;
#else
typedef int CStringExtrasLowerChar;
#endif

CStringExtrasLowerChar CStringExtras::ConvertToLowerCase(CStringExtrasLowerChar c) {
  const char value = static_cast< char >(c);
  if (value >= CCast::ToChar('A') && value <= CCast::ToChar('Z')) {
    return CCast::ToChar(c + CCast::ToChar(' '));
  }

  return c;
}

rstl::string CStringExtras::CreateFromInteger(int v) {
  int magnitude = v < 0 ? -v : v;
  int count = 0;
#if !RSTL_STRING_EXTRAS_AT_ACCESS
  schar digits[24];
#else
#if RSTL_STRING_EXTRAS_PROTO_API
  char digits[24];
#else
  signed char digits[24];
#endif
#endif
  if (v == 0) {
    return rstl::string_l("0");
  }

  while (magnitude > 0) {
    digits[count] = '0' + magnitude % 10;
    ++count;
    magnitude /= 10;
  }

  rstl::string ret;
  if (v < 0) {
    ret.append("-", -1);
  }

  for (int i = 0; i < count; ++i) {
    ret.append(1, digits[count - i - 1]);
  }

  return ret;
}

#if RSTL_STRING_CREATE_FROM_REAL
rstl::string CStringExtras::CreateFromReal(float v, int i) {
  char a[16];
  char b[RSTL_STRING_EXTRAS_PROTO_API ? 128 : 136];

#if RSTL_STRING_EXTRAS_PROTO_API
  int precision = i > 12 ? 12 : i;
  precision = precision > 0 ? precision : 0;
  auto_sprintf(a, "%%.%df", precision);
#else
  auto_sprintf(b, "%%.%df", (i > 12) ? 12 : i);
#endif
  auto_sprintf(b, a, v);
  return rstl::string(b);
}
#endif

#if RSTL_STRING_EXTRAS_PROTO_API
float CStringExtras::ConvertToReal(const rstl::string& str) {
  float result = 0.f;
  sscanf(TrimString(str).data(), "%f", &result);
  return result;
}

int CStringExtras::ConvertToInteger(const rstl::string& str) {
  rstl::string::const_iterator begin = str.begin();
  rstl::string::const_iterator end = str.end();
  while (begin != end && *begin == ' ') {
    ++begin;
  }
  while (end != begin && *(end - 1) == ' ') {
    end = end - 1;
  }
  if (end == begin) {
    RS_VERIFY_THROW_IN("CStringExtras.cpp", 447, false, kException_NotInt, "kException_NotInt");
  }

  int result = 0;
  int scale = 1;
  do {
    end -= 1;
    const char c = *end;
    if (c >= '0' && c <= '9') {
      result += scale * (c - '0');
      scale *= 10;
    } else if (c == '-' || c == '+') {
      if (c == '-') {
        result *= -1;
      }
      if (end == begin) {
        return result;
      }
      RS_VERIFY_THROW_IN("CStringExtras.cpp", 482, false, kException_NotInt, "kException_NotInt");
    } else {
      RS_VERIFY_THROW_IN("CStringExtras.cpp", 488, false, kException_NotInt, "kException_NotInt");
    }
  } while (end != begin);
  return result;
}

#endif

rstl::string CStringExtras::ConvertToANSI(const rstl::wstring& str) {
#if RSTL_STRING_EXTRAS_PROTO_API
  if (str.length() == 0) {
    return rstl::string();
  }
#endif
  rstl::string ret;
#if RSTL_STRING_EXTRAS_PROTO_API
  ret.reserve(str.size());
#else
  ret.reserve(str.size() + 1);
#endif

  for (int i = 0; i < static_cast< int >(str.size()); ++i) {
#if !RSTL_STRING_EXTRAS_AT_ACCESS
    ret.assign(ret + static_cast< char >(str.at(i)));
#else
    const char c = static_cast< char >(str.at(i));
    if (c != 0) {
      ret.append(1, c);
    }
#endif
  }
  return ret;
}

rstl::wstring CStringExtras::ConvertToUNICODE(const rstl::string& str) {
#if RSTL_UNICODE_EMPTY_EARLY_RETURN
  if (str.length() == 0) {
    return rstl::wstring();
  }

#endif
  rstl::wstring ret;
#if RSTL_STRING_EXTRAS_PROTO_API
  ret.reserve(str.size());
#else
  ret.reserve(str.size() + 1);
#endif

  for (int i = 0; i < static_cast< int >(str.size()); ++i) {
    ret.append(1, static_cast< wchar_t >(str.at(i)));
  }
  return ret;
}

rstl::string CStringExtras::ReadString(CInputStream& in) {
  rstl::string ret;
  int strLen = in.ReadInt32();
  ret.reserve(strLen);
  while (strLen > 0) {
    int len = strLen > 512u ? 512 : strLen;
    char tmp[512];
    in.ReadBytes(tmp, len);
    ret.append(tmp, len);
    strLen -= len;
  }

  return ret;
}

rstl::vector< rstl::string > CStringExtras::TokenizeString(const rstl::string& string,
                                                           const char* delims, int expectedSize) {
  rstl::vector< rstl::string > ret;
  if (expectedSize > 0) {
    ret.reserve(expectedSize);
  }

  const int size = string.length();
  int pos = 0;
  while (pos < size) {
    while (pos < size && strchr(delims, string[pos]) != nullptr) {
      ++pos;
    }
    if (pos == size) {
      break;
    }

    int end = pos + 1;
    while (end < size && strchr(delims, string[end]) == nullptr) {
      ++end;
    }
#if !RSTL_VECTOR_PUSH_BACK_UNSAFE
    ret.push_back(string.substr(pos, end - pos));
#else
    ret.push_back_unsafe(string.substr(pos, end - pos));
#endif
    pos = end + 1;
  }

  return ret;
}

#if RSTL_STRING_EXTRAS_PROTO_API
rstl::string CStringExtras::TrimString(const rstl::string& str) {
  rstl::string whitespace = rstl::string_l(" \t\n\r\"");
  return TrimString(str, whitespace);
}

rstl::string CStringExtras::TrimString(const rstl::string& str, const rstl::string& chars) {
  int first = 0;
  int last = str.length();
  while (first < last) {
    if (chars.find(str.at(first)) == -1) {
      break;
    }
    ++first;
  }
  while (last > first) {
    if (chars.find(str.at(last - 1)) == -1) {
      break;
    }
    --last;
  }
  return str.substr(first, last - first);
}

rstl::string CStringExtras::Format(const char* fmt, ...) {
  va_list args;
  va_start(args, fmt);
  const char* text = CBasics::Stringize(fmt, args);
  va_end(args);
  return rstl::string(text);
}
#endif

#if RSTL_STRING_LIST_FACTORY
CFactoryFnReturn FStringListFactory(const SObjectTag&,
#if RSTL_STRING_EXTRAS_PROTO_API
                                  const rstl::auto_ptr< uchar >& buffer, int size,
#else
                                  CInputStream& in,
#endif
                                  const CVParamTransfer&) {
#if RSTL_STRING_EXTRAS_PROTO_API
  CMemoryInStream in(buffer.get(), size);
  return rs_new_line_in("CStringExtras.cpp", 1141) rstl::vector< rstl::string >(in);
#else
  return rs_new rstl::vector< rstl::string >(in);
#endif
}
#endif
