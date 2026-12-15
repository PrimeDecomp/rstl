#ifndef _CSAVEREGION
#define _CSAVEREGION

#include "rstl/RstlVersions.h"
#include "rstl/types.h"

class COsContext;

// Prime-correlated name. The constructor allocates the save buffer from the arena; each game
// defines it next to `main`.
class CSaveRegion {
public:
  enum { kSaveBufferSize = RSTL_SAVE_REGION_LARGE ? 2000 : 128 };

  explicit CSaveRegion(COsContext& context);

  static void* GetSaveBuffer() { return mSaveBuffer; }

  static void* GetNonVolatileSettingsBuffer() { return mNonVolatileSettingsBuf; }

  // Guessed names. The restart buffer is aligned to a cache line.
  static uchar* GetSaveRegionEnd() { return reinterpret_cast< uchar* >(0x81200000); }

  static uchar* GetSaveRegionStart() { return GetSaveRegionEnd() - ((kSaveBufferSize + 31) & ~31); }

private:
  static void* mSaveBuffer;
  static void* mNonVolatileSettingsBuf;
};

#endif // _CSAVEREGION
