#ifndef _CWIIMESSAGEBOARD
#define _CWIIMESSAGEBOARD

#include "rstl/single_ptr.hpp"
#include "rstl/static_assert.hpp"
#include "rstl/vector.hpp"

// Guessed class and method names from the screenshot mail and WiiConnect24 calls.
class CWiiMessageBoard {
public:
  CWiiMessageBoard();
  bool Open();
  bool Close();
  bool SendScreenshot(uchar* pixels, int width, int height, uchar* buffer, uint bufferSize);
  int GetErrorCode() const;
  const char* GetErrorString() const;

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
#if RSTL_WII_MESSAGE_BOARD_LAYOUT
CHECK_SIZEOF(CWiiMessageBoard, 0x20)
#endif

extern CWiiMessageBoard* gpWiiMessageBoard; // Guessed name.

#endif // _CWIIMESSAGEBOARD
