#include "Kyoto/RevolutionNandFile.hpp"
#include "Kyoto/CDvdRequest.hpp"

#include "Kyoto/Alloc/CMemory.hpp"
#include "Kyoto/Basics/CInterruptGuard.hpp"

#include <dolphin/os.h>
#include <revolution/nand.h>

static int sPendingRequests; // Guessed name

static const char skCorruptNand[] =
    "\n\n\nThe Wii system memory has been\ncorrupted. Refer to the Wii Operations\n"
    "Manual for further instructions.";
static const char skNoNandBlocks[] =
    "\n\n\nThere is no more available space in\nWii system memory. Refer to the Wii\n"
    "Operations Manual for further information.";
static const char skNoNandFiles[] =
    "\n\n\nThere is no more available space\nin Wii system memory. Refer to the Wii\n"
    "Operations Manual for further information.";

static void ShowNandFatalError(int result) {
  const char* message = nullptr;
  switch (result) {
  case NAND_RESULT_CORRUPT:
  case NAND_RESULT_BUSY:
  case NAND_RESULT_ALLOC_FAILED:
    message = skCorruptNand;
    break;
  case NAND_RESULT_MAXBLOCKS:
    message = skNoNandBlocks;
    break;
  case NAND_RESULT_MAXFILES:
    message = skNoNandFiles;
    break;
  }
  if (message != nullptr) {
    static const GXColor foreground = {255, 255, 255, 0};
    const GXColor background = {0, 0, 0, 0};
    OSFatal(foreground, background, message);
  }
}

static int CheckNandResult(const rstl::string&, int result) {
  ShowNandFatalError(result);
  return result;
}

CNandFileRequest::CNandFileRequest(ENandFileOperation operation, CNandFile* file, void* buffer,
                                   uint length, int seekMode, int offset)
: mNext(nullptr)
, mFile(file)
, mOperation(operation)
, mBuffer(buffer)
, mLength(length)
, mSeekMode(seekMode)
, mOffset(offset)
, mComplete(false)
, mPositioned(false) {}

CNandFileRequest::~CNandFileRequest() { WaitUntilComplete(); }

void CNandFileRequest::WaitUntilComplete() {
  while (!IsComplete()) {
    if (mFile->IsFailed()) {
      break;
    }
  }
}

bool CNandFileRequest::IsComplete() {
  if (mFile->IsFailed()) {
    return true;
  }
  return mComplete;
}

bool CNandFileRequest::IsReady() { return true; }

void CNandFileRequest::PostCancelRequest() {}

void CNandFileRequest::SetNext(CNandFileRequest* next) { mNext = next; }

void CNandFileRequest::SetPositioned(bool positioned) { mPositioned = positioned; }

void CNandFileRequest::SetComplete(bool complete) { mComplete = complete; }

CNandFile* CNandFileRequest::GetFile() const { return mFile; }

CNandFileRequest* CNandFileRequest::GetNext() const { return mNext; }

ENandFileOperation CNandFileRequest::GetOperation() const { return mOperation; }

void* CNandFileRequest::GetBuffer() const { return mBuffer; }

uint CNandFileRequest::GetLength() const { return mLength; }

int CNandFileRequest::GetSeekMode() const { return mSeekMode; }

int CNandFileRequest::GetOffset() const { return mOffset; }

bool CNandFileRequest::IsPositioned() const { return mPositioned; }

CNandFile::CNandFile(const char* path, EMode mode)
: mPath(path)
, mResult(NAND_RESULT_OK)
, mScratchBuffer(
      mode & kM_Safe
          ? static_cast< uchar* >(CMemory::Alloc(
                kScratchSize, IAllocator::EHint(IAllocator::kHI_RoundUpLen | IAllocator::kHI_MEM2)))
          : nullptr)
, mSkipClose(false)
, mSafe((mode & kM_Safe) != 0) {
  NANDSetUserData(&mCommand, nullptr);
  const uint flags = mode;
  if (!(flags & kM_Delete)) {
    if (flags == kM_Replace) {
      mDeleteRequest = QueueRequest(kNFO_Delete, nullptr, 0, -1, 0);
    }
    if ((flags & kM_Replace) == kM_Replace) {
      mCreateRequest = QueueRequest(kNFO_Create, nullptr, 0, -1, 0);
    }
    mOpenRequest = QueueRequest(mSafe ? kNFO_SafeOpen : kNFO_Open, nullptr, mode, -1, 0);
  }
}

CNandFile::~CNandFile() {
  Wait();
  if (!mSkipClose) {
    if (mSafe) {
      NANDSafeClose(&mFileInfo);
    } else {
      NANDClose(&mFileInfo);
    }
  }
}

bool CNandFile::IsFailed() const {
  if (mResult == NAND_RESULT_OK || mResult == kResultPending) {
    return false;
  }
  return true;
}

int CNandFile::GetResult() const { return mResult; }

void CNandFile::Read(void* data, uint length) {
  Wait();
  const int result = NANDRead(&mFileInfo, data, length);
  if (result >= 0) {
    mResult = CheckNandResult(GetPath(), NAND_RESULT_OK);
  } else {
    mResult = CheckNandResult(GetPath(), result);
  }
}

CNandFileRequest* CNandFile::ReadAsync(void* data, uint length) {
  return QueueRequest(kNFO_Read, data, length, -1, 0);
}

void CNandFile::Read(void* data, uint length, int seekMode, int offset) {
  Wait();
  Seek(seekMode, offset);
  if (mResult == NAND_RESULT_OK) {
    Read(data, length);
  }
}

CNandFileRequest* CNandFile::ReadAsync(void* data, uint length, int seekMode, int offset) {
  return QueueRequest(kNFO_SeekRead, data, length, seekMode, offset);
}

void CNandFile::Write(const void* data, uint length) {
  Wait();
  const int result = NANDWrite(&mFileInfo, data, length);
  if (result >= 0) {
    mResult = CheckNandResult(GetPath(), NAND_RESULT_OK);
  } else {
    mResult = CheckNandResult(GetPath(), result);
  }
}

CNandFileRequest* CNandFile::WriteAsync(const void* data, uint length) {
  return QueueRequest(kNFO_Write, const_cast< void* >(data), length, -1, 0);
}

void CNandFile::Write(const void* data, uint length, int seekMode, int offset) {
  Wait();
  Seek(seekMode, offset);
  if (mResult == NAND_RESULT_OK) {
    Write(data, length);
  }
}

CNandFileRequest* CNandFile::WriteAsync(const void* data, uint length, int seekMode, int offset) {
  return QueueRequest(kNFO_SeekWrite, const_cast< void* >(data), length, seekMode, offset);
}

void CNandFile::Seek(int seekMode, int offset) {
  int origin = 0;
  Wait();
  switch (seekMode) {
  case 0:
    origin = 0;
    break;
  case 1:
    origin = 1;
    break;
  case 2:
    origin = 2;
    break;
  }
  const int result = NANDSeek(&mFileInfo, offset, origin);
  if (result >= 0) {
    mResult = CheckNandResult(GetPath(), NAND_RESULT_OK);
  } else {
    mResult = CheckNandResult(GetPath(), result);
  }
}

CNandFileRequest* CNandFile::SeekAsync(int seekMode, int offset) {
  return QueueRequest(kNFO_Seek, nullptr, 0, seekMode, offset);
}

const rstl::string& CNandFile::GetPath() const { return mPath; }

void CNandFile::Delete() {
  const int result = NANDDelete(mPath.c_str());
  mResult = CheckNandResult(GetPath(), result);
  if (mResult == NAND_RESULT_NOEXISTS) {
    mResult = NAND_RESULT_OK;
  }
}

CNandFileRequest* CNandFile::DeleteAsync() { return QueueRequest(kNFO_Delete, nullptr, 0, -1, 0); }

CNandFileRequest* CNandFile::CloseAsync() {
  mSkipClose = true;
  return QueueRequest(mSafe ? kNFO_SafeClose : kNFO_Close, nullptr, 0, -1, 0);
}

void CNandFile::Wait() {
  while (NANDGetUserData(&mCommand) != nullptr) {
    if (IsFailed()) {
      break;
    }
    OSYieldThread();
  }
}

int CNandFile::GetStatus(const char* path) {
  const rstl::string file(path);
  NANDStatus status;
  return CheckNandResult(file, NANDGetStatus(path, &status));
}

#if RSTL_RETAIL_CORRUPTION
int ReadNandDirectory(const char* path, char* names, u32* count) {
  const rstl::string file = rstl::string_l("");
  return CheckNandResult(file, NANDReadDir(path, names, count));
}
#endif

int CheckNandSpace(u32 blocks, u32 files, u32* flags) { // Guessed name
  const rstl::string file = rstl::string_l("");
  return CheckNandResult(file, NANDCheck(blocks, files, flags));
}

CNandFileRequest* CNandFile::QueueRequest(ENandFileOperation operation, void* buffer, uint length,
                                          int seekMode, int offset) {
  if (IsFailed()) {
    return nullptr;
  }
  CNandFileRequest* request =
      rs_new CNandFileRequest(operation, this, buffer, length, seekMode, offset);
  bool start = false;
  {
    CRestorableInterruptGuard guard;
    CNandFileRequest* pending = static_cast< CNandFileRequest* >(NANDGetUserData(&mCommand));
    if (pending == nullptr) {
      NANDSetUserData(&mCommand, request);
      start = true;
    } else {
      CNandFileRequest* next = pending->GetNext();
      while (next != nullptr) {
        pending = next;
        next = pending->GetNext();
      }
      pending->SetNext(request);
    }
  }
  if (start) {
    StartRequest(&mCommand, request);
  }
  return request;
}

int CNandFile::SeekAsync(NANDCommandBlock* block, const CNandFileRequest* request) {
  int origin = 0;
  switch (request->GetSeekMode()) {
  case 0:
    origin = 0;
    break;
  case 1:
    origin = 1;
    break;
  case 2:
    origin = 2;
    break;
  }
  const int result =
      NANDSeekAsync(&mFileInfo, request->GetOffset(), origin, CompleteRequest, block);
  return CheckNandResult(GetPath(), result);
}

void CNandFile::StartRequest(NANDCommandBlock* block, const CNandFileRequest* request) {
  if (IsFailed()) {
    return;
  }
  CRestorableInterruptGuard guard;
  const ENandFileOperation operation = request->GetOperation();
  int result = NAND_RESULT_INVALID;
  switch (operation) {
  case kNFO_Delete:
    result = NANDDeleteAsync(mPath.c_str(), CompleteRequest, block);
    break;
  case kNFO_Create:
    result = NANDCreateAsync(mPath.c_str(),
                             NAND_PERM_RUSR | NAND_PERM_WUSR | NAND_PERM_RGRP | NAND_PERM_WGRP, 0,
                             CompleteRequest, block);
    break;
  case kNFO_Open:
  case kNFO_SafeOpen: {
    int access = NAND_ACCESS_NONE;
    if ((request->GetLength() & kM_Read) == kM_Read) {
      access |= NAND_ACCESS_READ;
    }
    if ((request->GetLength() & kM_Replace) == kM_Replace) {
      access |= NAND_ACCESS_WRITE;
    }
    if (operation == kNFO_SafeOpen) {
      result = NANDPrivateSafeOpenAsync(mPath.c_str(), &mFileInfo, access, mScratchBuffer.get(),
                                        kScratchSize, CompleteRequest, block);
    } else {
      result = NANDOpenAsync(mPath.c_str(), &mFileInfo, access, CompleteRequest, block);
    }
    break;
  }
  case kNFO_Seek:
    result = SeekAsync(block, request);
    break;
  case kNFO_SeekRead:
    if (!request->IsPositioned()) {
      result = SeekAsync(block, request);
    } else {
      result = NANDReadAsync(&mFileInfo, request->GetBuffer(), request->GetLength(),
                             CompleteRequest, block);
    }
    break;
  case kNFO_Read:
    result = NANDReadAsync(&mFileInfo, request->GetBuffer(), request->GetLength(), CompleteRequest,
                           block);
    break;
  case kNFO_SeekWrite:
    if (!request->IsPositioned()) {
      result = SeekAsync(block, request);
    } else {
      result = NANDWriteAsync(&mFileInfo, request->GetBuffer(), request->GetLength(),
                              CompleteRequest, block);
    }
    break;
  case kNFO_Write:
    result = NANDWriteAsync(&mFileInfo, request->GetBuffer(), request->GetLength(), CompleteRequest,
                            block);
    break;
  case kNFO_Close:
    result = NANDCloseAsync(&mFileInfo, CompleteRequest, block);
    break;
  case kNFO_SafeClose:
    result = NANDSafeCloseAsync(&mFileInfo, CompleteRequest, block);
    break;
  case kNFO_GetLength:
    result = NANDGetLengthAsync(&mFileInfo, static_cast< u32* >(request->GetBuffer()),
                                CompleteRequest, block);
    break;
  case kNFO_Tell:
    result = NANDTellAsync(&mFileInfo, static_cast< u32* >(request->GetBuffer()), CompleteRequest,
                           block);
    break;
  }
  result = CheckNandResult(GetPath(), result);
  if (result == NAND_RESULT_OK) {
    mResult = kResultPending;
    ++sPendingRequests;
  } else {
    mResult = result;
  }
}

void CNandFile::CompleteRequest(s32 result, NANDCommandBlock* block) {
  --sPendingRequests;
  CNandFileRequest* request = static_cast< CNandFileRequest* >(NANDGetUserData(block));
  CNandFile* file = request->GetFile();
  if ((request->GetOperation() == kNFO_SeekRead || request->GetOperation() == kNFO_SeekWrite) &&
      !request->IsPositioned()) {
    request->SetPositioned(true);
    file->StartRequest(block, request);
    return;
  }

  if (result <= NAND_RESULT_OK) {
    file->mResult = CheckNandResult(file->GetPath(), result);
  } else {
    file->mResult = CheckNandResult(file->GetPath(), NAND_RESULT_OK);
  }
  switch (request->GetOperation()) {
  case kNFO_Delete:
    if (file->mResult == NAND_RESULT_NOEXISTS) {
      file->mResult = NAND_RESULT_OK;
    }
    break;
  case kNFO_Create:
    if (file->mResult == NAND_RESULT_EXISTS) {
      file->mResult = NAND_RESULT_OK;
    }
    break;
  }

  request->SetComplete(true);
  if (!file->IsFailed()) {
    CNandFileRequest* next = request->GetNext();
    NANDSetUserData(block, next);
    if (next != nullptr) {
      file->StartRequest(block, next);
    }
  } else {
    NANDSetUserData(block, nullptr);
  }

  if (request == file->mDeleteRequest.get()) {
    file->mDeleteRequest = nullptr;
  }
  if (request == file->mCreateRequest.get()) {
    file->mCreateRequest = nullptr;
  }
  if (request == file->mOpenRequest.get()) {
    file->mOpenRequest = nullptr;
  }
}

bool HasPendingNandRequests() { return sPendingRequests > 0; } // Guessed name

int CNandFileRequest::GetMediaType() const { return CDvdRequest::kMT_NAND; }
