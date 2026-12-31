#ifndef _PAKFILECACHE
#define _PAKFILECACHE

#include "Kyoto/CDvdFile.hpp"
#include "Kyoto/RevolutionNandFile.hpp"
#include "rstl/auto_ptr.hpp"
#include "rstl/reserved_vector.hpp"
#include "rstl/single_ptr.hpp"
#include "rstl/string.hpp"

// Guessed class and method names
class CPakFileCache {
public:
  explicit CPakFileCache(const char* filename);

  const rstl::string& GetFilename() const { return mFilename; }
  const rstl::string& GetDecodedFilename() const { return mDecodedFilename; }
  int GetPosition() const { return mPosition; }
  bool IsARAMFile() const { return mUseNand; }
  bool IsARAMFileLoaded();
  CDvdRequest* AsyncRead(void* buffer, uint size, int priority);
  CDvdRequest* AsyncSeekRead(void* buffer, uint size, ESeekOrigin origin, int offset,
                             int priority = 2);
  void SyncSeekRead(void* buffer, uint size, ESeekOrigin origin, int offset, int priority = 2);

private:
  rstl::string mFilename;
  int mPosition;
  bool mUseNand;
  rstl::single_ptr< CDvdFile > mDvd;
  rstl::single_ptr< CNandFile > mNand;
  rstl::string mDecodedFilename;
  rstl::string mNandPath;
  int mState;
  rstl::single_ptr< uchar > mDvdHeader;
  rstl::single_ptr< uchar > mNandHeader;
  rstl::reserved_vector< rstl::auto_ptr< uchar >, 2 > mBuffers;
  int mBufferIndex;
  rstl::single_ptr< CDvdRequest > mDvdRequest;
  rstl::single_ptr< CDvdRequest > mNandRequest;
  int mRemaining;
  int mReadSize;
  CPakFileCache* mNext;
};
CHECK_SIZEOF(CPakFileCache, 0x6c)

#endif // _PAKFILECACHE
