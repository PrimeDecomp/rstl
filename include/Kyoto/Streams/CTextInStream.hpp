#ifndef KYOTO_STREAMS_CTEXTINSTREAM_HPP
#define KYOTO_STREAMS_CTEXTINSTREAM_HPP

#include "rstl/string.hpp"

class CInputStream;

// Reads newline-terminated text lines from a binary input stream.
class CTextInStream {
public:
  CTextInStream(CInputStream& input, int length);
  rstl::string GetNextLine();
  bool IsEOF() const { return mIsEOF; }

private:
  size_t mLength;
  bool mIsEOF;
  CInputStream& mStream;
};

#endif
