#include "Kyoto/Streams/CTextInStream.hpp"

#include "Kyoto/Streams/CInputStream.hpp"
#include "rstl/RstlVersions.h"

CTextInStream::CTextInStream(CInputStream& input, int length)
: mLength(length), mIsEOF(false), mStream(input) {}

rstl::string CTextInStream::GetNextLine() {
  rstl::string line;
  line.reserve(128);
  while (!mIsEOF) {
    const char c = mStream.ReadChar();
    if (c == '\0') {
      mIsEOF = true;
      continue;
    }
#if !RSTL_PRIME1
    if (mStream.GetReadPosition() == mLength) {
      mIsEOF = true;
    }
#endif
    if (c == '\n') {
      break;
    }
    line.append(rstl::string(c));
#if RSTL_PRIME1
    if (mStream.GetReadPosition() == mLength) {
      mIsEOF = true;
    }
#endif
  }
  return line;
}
