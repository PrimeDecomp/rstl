#ifndef _CZIPSUPPORT
#define _CZIPSUPPORT

#include "rstl/single_ptr.hpp"
#include "rstl/types.h"

class CZipSupport {
public:
  static bool InflateMemory(const void* source, uint sourceLength, void* output,
                            uint& outputLength);
  static void DeflateMemory(const void* source, uint sourceLength, void* output,
                            uint& outputLength);
  static void* AllocAndInflateMemory(const void* source, uint sourceLength, uint* outputLength);
  static bool Decompress(const void* source, uint sourceLength, void* output, uint outputLength);
  static void* Alloc(void* ptr, uint w1, uint w2);
  static void Free(void*, void*);
};

#endif // _CZIPSUPPORT
