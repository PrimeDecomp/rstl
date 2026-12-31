#ifndef _REVOLUTIONNANDFILE
#define _REVOLUTIONNANDFILE

#include "Kyoto/CDvdRequest.hpp"
#include "rstl/single_ptr.hpp"
#include "rstl/static_assert.hpp"
#include "rstl/string.hpp"

#include <revolution/nand.h>

// Guessed names for the file operations carried by the NAND request queue.
enum ENandFileOperation {
  kNFO_Delete,
  kNFO_Create,
  kNFO_Open,
  kNFO_SafeOpen,
  kNFO_Seek,
  kNFO_Read,
  kNFO_Write,
  kNFO_SeekRead,
  kNFO_SeekWrite,
  kNFO_Close,
  kNFO_SafeClose,
  kNFO_GetLength,
  kNFO_Tell,
};

class CNandFile;

// Guessed class and method names.
class CNandFileRequest : public CDvdRequest {
public:
  CNandFileRequest(ENandFileOperation operation, CNandFile* file, void* buffer, uint length,
                   int seekMode, int offset);
  ~CNandFileRequest() override;
  void WaitUntilComplete() override;
  bool IsReady() override;
  bool IsComplete() override;
  void PostCancelRequest() override;
  int GetMediaType() const override;

  void SetNext(CNandFileRequest* next);
  void SetPositioned(bool positioned);
  void SetComplete(bool complete);
  CNandFile* GetFile() const;
  CNandFileRequest* GetNext() const;
  ENandFileOperation GetOperation() const;
  void* GetBuffer() const;
  uint GetLength() const;
  int GetSeekMode() const;
  int GetOffset() const;
  bool IsPositioned() const;

private:
  CNandFileRequest* mNext;
  CNandFile* mFile;
  ENandFileOperation mOperation;
  void* mBuffer;
  uint mLength;
  int mSeekMode;
  int mOffset;
  volatile bool mComplete : 1;
  bool mPositioned : 1;
};

// Guessed class and method names.
class CNandFile {
public:
  enum EMode {
    kM_Read = 1,
    kM_Replace = 2,
    kM_Delete = 4,
    kM_Safe = 8,
    kM_Update = kM_Replace | kM_Safe,
  };
  enum { kResultPending = -127 };

  CNandFile(const char* path, EMode mode);
  virtual ~CNandFile();
  void Read(void* data, uint length);
  void Read(void* data, uint length, int seekMode, int offset);
  CNandFileRequest* ReadAsync(void* data, uint length); // Guessed name
  CNandFileRequest* ReadAsync(void* data, uint length, int seekMode, int offset);
  void Write(const void* data, uint length);
  void Write(const void* data, uint length, int seekMode, int offset);
  CNandFileRequest* WriteAsync(const void* data, uint length); // Guessed name
  CNandFileRequest* WriteAsync(const void* data, uint length, int seekMode, int offset);
  CNandFileRequest* SeekAsync(int seekMode, int offset); // Guessed name
  void Delete();
  CNandFileRequest* DeleteAsync();
  CNandFileRequest* CloseAsync(); // Guessed name
  int GetResult() const;
  bool IsFailed() const;
  static int GetStatus(const char* path);

private:
  enum { kScratchSize = 0x1000 };

  void Seek(int seekMode, int offset);
  const rstl::string& GetPath() const;
  void Wait();
  CNandFileRequest* QueueRequest(ENandFileOperation operation, void* buffer, uint length,
                                 int seekMode, int offset);
  int SeekAsync(NANDCommandBlock* block, const CNandFileRequest* request);
  void StartRequest(NANDCommandBlock* block, const CNandFileRequest* request);
  static void CompleteRequest(s32 result, NANDCommandBlock* block);

  rstl::string mPath;
  int mResult;
  NANDCommandBlock mCommand;
  NANDFileInfo mFileInfo;
  rstl::single_ptr< CNandFileRequest > mDeleteRequest;
  rstl::single_ptr< CNandFileRequest > mCreateRequest;
  rstl::single_ptr< CNandFileRequest > mOpenRequest;
  rstl::single_ptr< uchar > mScratchBuffer;
  bool mSkipClose : 1;
  bool mSafe : 1;
};

bool HasPendingNandRequests(); // Guessed name
#if RSTL_RETAIL_CORRUPTION
int ReadNandDirectory(const char* path, char* names, u32* count); // Guessed name
#endif
int CheckNandSpace(u32 blocks, u32 files, u32* flags); // Guessed name

CHECK_SIZEOF(CNandFileRequest, 0x24)

#endif // _REVOLUTIONNANDFILE
