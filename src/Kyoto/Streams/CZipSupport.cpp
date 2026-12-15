#include "Kyoto/Streams/CZipSupport.hpp"
#include "rstl/RstlVersions.h"
#include "Kyoto/Alloc/Assert.hpp"
#include "Kyoto/Alloc/CMemory.hpp"

#include <zlib.h>

static bool DeflateMemory(const void* source, uint sourceLength, void* output, uint& outputLength) {
  z_stream stream;
  stream.zalloc = CZipSupport::Alloc;
  stream.zfree = CZipSupport::Free;
  stream.opaque = nullptr;
  stream.next_in = static_cast< unsigned char* >(const_cast< void* >(source));
  stream.avail_in = sourceLength;
  stream.next_out = static_cast< unsigned char* >(output);
  stream.avail_out = outputLength;
  if (deflateInit(&stream, Z_DEFAULT_COMPRESSION) != Z_OK) {
    return false;
  }
  const int result = deflate(&stream, Z_FINISH);
  outputLength = stream.total_out;
  deflateEnd(&stream);
  return result == Z_STREAM_END;
}

void* CZipSupport::Alloc(void* ptr1, uint w1, uint w2) { return rs_new_line(19) uchar[w1 * w2]; }

void CZipSupport::Free(void* ptr1, void* ptr2) {
  if (ptr2 == nullptr) {
    return;
  }
  delete[] static_cast< uchar* >(ptr2);
}

#if !RSTL_KYOTO_BLOCK_INPUT_STREAM
bool CZipSupport::Decompress(const void* source, uint sourceLength, void* output,
                             uint outputLength) {
  z_stream stream;
  stream.zalloc = Alloc;
  stream.zfree = Free;
  stream.opaque = 0;
  stream.next_in = static_cast< unsigned char* >(const_cast< void* >(source));
  stream.avail_in = sourceLength;

  int err = inflateInit(&stream);
  RS_VERIFY_THROW(67, err == Z_OK, false, "Error in inflateInit");

  stream.next_out = static_cast< unsigned char* >(output);
  stream.avail_out = outputLength;

  while (err != Z_STREAM_END) {
    err = inflate(&stream, 0);
    RS_VERIFY_THROW(76, err == Z_OK || err == Z_STREAM_END, false,
                    "CInputStream::kException_StreamError");
  }
  inflateEnd(&stream);
  return true;
}
#endif
