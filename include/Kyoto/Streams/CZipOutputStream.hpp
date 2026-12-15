#ifndef _CZIPOUTPUTSTREAM
#define _CZIPOUTPUTSTREAM

#include "rstl/RstlVersions.h"

#include "Kyoto/Streams/COutputStream.hpp"

#include "rstl/auto_ptr.hpp"

#include <zlib.h>

class CZipOutputStream : public COutputStream {
public:
  CZipOutputStream(COutputStream* out, int level);
  ~CZipOutputStream() override;

  void Finish();
  bool Process(bool finish);
  void Write(const void* ptr, size_t len) override;

#if RSTL_KYOTO_ZIP_OUTPUT_FINISH
  int GetCompressedBytesWritten();
#else
  int GetCompressedBytesWritten() { return mCompressedBytesWritten; }
#endif

private:
  COutputStream* mOutput;
  int mCompressedBytesWritten;
  rstl::auto_ptr< z_stream > mZStream;
#if RSTL_KYOTO_ZIP_OUTPUT_FINISH
  bool mFinished;
#else
  int mUnk;
#endif
};

CHECK_CHILD_SIZEOF(CZipOutputStream, COutputStream, 0x14)

#endif // _CZIPOUTPUTSTREAM
