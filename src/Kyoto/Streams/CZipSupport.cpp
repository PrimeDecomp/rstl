#include "Kyoto/Streams/CZipSupport.hpp"
#include "Kyoto/Alloc/Assert.hpp"
#include "Kyoto/Alloc/CMemory.hpp"
#include "rstl/RstlVersions.h"
#if RSTL_KYOTO_ZIP_LOCKED_CACHE
#include "rstl/locked_cache_allocator.hpp"
#endif

#include <zlib.h>

void* CZipSupport::Alloc(void* ptr1, uint w1, uint w2) { return rs_new_line(19) uchar[w1 * w2]; }

void CZipSupport::Free(void* ptr1, void* ptr2) {
  if (ptr2 == nullptr) {
    return;
  }
  delete[] static_cast< uchar* >(ptr2);
}

#if RSTL_KYOTO_ZIP_LOCKED_CACHE
namespace {
struct SDeflateWorkspace {
  rstl::locked_cache_allocator mAllocator;
  uchar* mDeflateState;

  SDeflateWorkspace() : mDeflateState(nullptr) {}

  static void* Alloc(void* opaque, uint count, uint size) {
    SDeflateWorkspace* workspace = static_cast< SDeflateWorkspace* >(opaque);
    if (!workspace->mDeflateState) {
      workspace->mAllocator.allocate(workspace->mDeflateState, count * size);
      return workspace->mDeflateState;
    }
    return CZipSupport::Alloc(nullptr, count, size);
  }

  static void Free(void* opaque, void* ptr) {
    SDeflateWorkspace* workspace = static_cast< SDeflateWorkspace* >(opaque);
    if (ptr == workspace->mDeflateState) {
      workspace->mAllocator.deallocate(workspace->mDeflateState);
      workspace->mDeflateState = nullptr;
    } else {
      CZipSupport::Free(nullptr, ptr);
    }
  }
};
} // namespace
#endif

void CZipSupport::DeflateMemory(const void* source, uint sourceLength, void* output,
                                uint& outputLength) {
  z_stream stream;
#if RSTL_KYOTO_ZIP_LOCKED_CACHE
  SDeflateWorkspace workspace;
  stream.zalloc = SDeflateWorkspace::Alloc;
  stream.zfree = SDeflateWorkspace::Free;
  stream.opaque = &workspace;
#else
  stream.zalloc = Alloc;
  stream.zfree = Free;
  stream.opaque = nullptr;
#endif
  if (deflateInit(&stream, Z_BEST_COMPRESSION) != Z_OK) {
    outputLength = 0;
    return;
  }
  stream.next_in = static_cast< Bytef* >(const_cast< void* >(source));
  stream.avail_in = sourceLength;
  stream.next_out = static_cast< Bytef* >(output);
  stream.avail_out = outputLength;
  const int result = deflate(&stream, Z_FINISH);
  outputLength = result == Z_STREAM_END ? stream.total_out : 0;
  deflateEnd(&stream);
}

bool CZipSupport::InflateMemory(const void* source, uint sourceLength, void* output,
                                uint& outputLength) {
  z_stream stream;
  stream.next_in = static_cast< Bytef* >(const_cast< void* >(source));
  stream.avail_in = sourceLength;
  stream.zalloc = Alloc;
  stream.zfree = Free;
  stream.opaque = nullptr;
  if (inflateInit(&stream) != Z_OK) {
    return false;
  }
  stream.next_out = static_cast< Bytef* >(output);
  stream.avail_out = outputLength;
  int result;
  do {
    result = inflate(&stream, Z_NO_FLUSH);
  } while (result == Z_OK);
  outputLength = stream.total_out;
  inflateEnd(&stream);
  return result == Z_STREAM_END;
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

void* CZipSupport::AllocAndInflateMemory(const void* source, uint sourceLength,
                                         uint* outputLength) {
  if (source == nullptr || sourceLength < sizeof(uint)) {
    return nullptr;
  }
  const uchar* data = static_cast< const uchar* >(source);
  uint size = (uint(data[0]) << 24) | (uint(data[1]) << 16) | (uint(data[2]) << 8) | data[3];
  uchar* output = rs_new_line(89) uchar[size];
  if (!output) {
    return nullptr;
  }
  if (!InflateMemory(data + sizeof(uint), sourceLength - sizeof(uint), output, size)) {
    delete[] output;
    return nullptr;
  }
  if (outputLength) {
    *outputLength = size;
  }
  return output;
}
