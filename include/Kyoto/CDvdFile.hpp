#ifndef _CDVDFILE
#define _CDVDFILE
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/CDvdRequest.hpp"
#if RSTL_RETAIL_CORRUPTION
#include "Kyoto/TFunctor.hpp"
#endif
#include "rstl/types.h"
#include <stdint.h>

#include "rstl/auto_ptr.hpp"
#include "rstl/reserved_vector.hpp"
#include "rstl/single_ptr.hpp"
#include "rstl/string.hpp"

struct DVDFileInfo;

enum ESeekOrigin {
  kSO_Begin, // Metaforce guess, alternate guess kSO_Set
  kSO_Cur, // Metaforce guess, alternate guess kSO_Current
  kSO_End, // Metaforce guess
};

class CDvdFile;
struct CDvdFileARAM;
class CDvdFile {
public:
  CDvdFile(const char* name);
  ~CDvdFile();

  uint Length() { return mSize; }
#if RSTL_RETAIL_CORRUPTION
  CDvdRequest* AsyncRead(void* buf, uint len, int priority); // Guessed name
  CDvdRequest* AsyncSeekRead(void* buf, uint len, ESeekOrigin, int offset, int priority);
  // Guessed names
  CDvdRequest* AsyncSeekRead(void* buf, uint len, ESeekOrigin, int offset, int priority,
                             const TFunctor1< void* >& callback, void* context);
  void Seek(ESeekOrigin origin, int offset);
  void SetCallback(const TFunctor1< void* >& callback);
  void SyncSeekRead(void* buf, uint len, ESeekOrigin, int offset, int priority);
#else
  void HandleDVDInterrupt();
  void HandleARAMInterrupt();
  void PingARAMTransfer();
  void TryARAMFile();
  void PushARAMFileLoad();
  void PopARAMFileLoad();
  bool IsARAMFileLoaded();

  void StartARAMFileLoad();
  void StallForARAMFile();
#endif
  CDvdRequest* SyncRead(void* buf, uint len);
  void BlockingRead(void* buf, uint len); // Guessed name
  void SyncSeekRead(void* buf, uint len, ESeekOrigin, int offset);
  CDvdRequest* AsyncSeekRead(void* buf, uint len, ESeekOrigin, int offset);
  void CloseFile();
  void CalcFileOffset(int offset, ESeekOrigin origin);
  void UpdateFilePos(int pos);
  const int GetFileSize() const { return mSize; }
  static bool FileExists(const char*);
#if !RSTL_RETAIL_CORRUPTION
  bool IsARAMFile() const { return mARAMAllocated; }
  static void DVDARAMXferCallback(s32, DVDFileInfo*);
  static void ARAMARAMXferCallback(uintptr_t addr);
#endif

  static void internalCallback(s32, DVDFileInfo*);
  const rstl::string& GetFilename() const { return mFilename; }

private:
  int mFileEntry;
#if !RSTL_RETAIL_CORRUPTION
  uchar* mARAMBuffer;
  bool mARAMAllocated;
  bool mARAMPopped;
  rstl::single_ptr< CDvdFileARAM > mARAMFile;
#endif
  int mOffset;
  int mSize;
  rstl::string mFilename;
#if RSTL_RETAIL_CORRUPTION
  TFunctor1< void* > mCallback; // Guessed name and argument type
#endif
};
#if RSTL_RETAIL_CORRUPTION
CHECK_SIZEOF(CDvdFile, 0x30)
#elif !RSTL_PRIME1 || RSTL_VERSION < RSTL_R3IJ
CHECK_SIZEOF(CDvdFile, 0x28)
#endif

// Guessed name. Set whenever a DVD read is issued or completes; retail code never reads it.
extern bool gDvdActivity;

#endif // _CDVDFILE
