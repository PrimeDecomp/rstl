#ifndef _CWIICONNECT24
#define _CWIICONNECT24

#include "rstl/single_ptr.hpp"
#include "rstl/static_assert.hpp"
#include "rstl/vector.hpp"

// The class name and GetLastError* come from the Trilogy selfiles; the other names are guessed.
// This is the part Trilogy's Echoes uses; Corruption's class also handles friends and the inbox.
class CWiiConnect24 {
public:
  CWiiConnect24();
  bool Open();
  bool Close();
  bool SendScreenshot(uchar* pixels, int width, int height, uchar* buffer, uint bufferSize);
  int GetLastErrorCode() const;
  const char* GetLastErrorStringName() const;

private:
  enum EError {
    kE_None = -1,
    kE_Retry,
    kE_CorruptedFile,
    kE_UpdateRequired,
    kE_OtherFatalError,
    kE_Disabled,
    kE_InternetSettings,
    kE_Count,
  };

  void CloseFileSystem();
  bool Send(const uchar* image, uint size);
  bool CheckError(int result, const char* operation);

  rstl::single_ptr< uchar > mWorkBuffer;
  rstl::single_ptr< uchar > mFileSystemBuffer;
  rstl::vector< uint > x8_;
  bool x14_;
  int mErrorCode;
  EError mError;
};
#if RSTL_WII_LAYOUT_CHECKS
CHECK_SIZEOF(CWiiConnect24, 0x20)
#endif

extern CWiiConnect24* gpWiiConnect24; // Guessed name.

#endif // _CWIICONNECT24
