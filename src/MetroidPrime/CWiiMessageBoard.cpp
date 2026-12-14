#include "MetroidPrime/CWiiMessageBoard.hpp"

#include "Kyoto/Alloc/CMemory.hpp"
#include "Kyoto/Text/CStringTable.hpp"
#include "revolution/nwc24/NWC24Config.h"
#include "revolution/nwc24/NWC24Manage.h"
#include "revolution/nwc24/NWC24MsgCommit.h"
#include "revolution/nwc24/NWC24MsgObj.h"
#include "revolution/odh.hpp"
#include "revolution/vf/d_vf.h"
#include "rstl/auto_ptr.hpp"
#include "rstl/string.hpp"

#if RSTL_MESSAGE_BOARD_PRECHECK
extern "C" NWC24Err NWC24Check(int mode);
#endif

static const char* const skScreenshotSource = "ScreenshotSource";
static const char* const skScreenshotMessage = "ScreenshotMessage";
static const char* const skErrorStrings[] = {
    "WC24Retry",           "WC24CorruptedFile", "WC24UpdateRequired",
    "WC24OtherFatalError", "WC24Disabled",      "WC24InternetSettings",
};

CWiiMessageBoard::CWiiMessageBoard() : x14_(false), mErrorCode(0), mError(kE_None) {
  x8_.reserve(8);
}

bool CWiiMessageBoard::Open() {
  if (!mWorkBuffer.null()) {
    return true;
  }
  const IAllocator::EHint hint = static_cast< IAllocator::EHint >(6);
  const uint bufferSize = 0x4000;
  mFileSystemBuffer = static_cast< uchar* >(CMemory::Alloc(bufferSize, hint));
  VFInitEx(mFileSystemBuffer.get(), bufferSize);
  mWorkBuffer = static_cast< uchar* >(CMemory::Alloc(bufferSize, hint));
  if (CheckError(NWC24OpenLib(mWorkBuffer.get()), "NWC24OpenLib()")) {
    NWC24CloseLib();
    mWorkBuffer = nullptr;
    CloseFileSystem();
    return false;
  }
  return true;
}

bool CWiiMessageBoard::Close() {
  if (mWorkBuffer.null()) {
    return true;
  }
  if (NWC24CloseLib() != NWC24_OK) {
    return false;
  }
  mWorkBuffer = nullptr;
  CloseFileSystem();
  return true;
}

void CWiiMessageBoard::CloseFileSystem() {
  VFFinalize();
  mFileSystemBuffer = nullptr;
}

bool CWiiMessageBoard::SendScreenshot(uchar* pixels, int width, int height, uchar* buffer,
                                      uint bufferSize) {
#if RSTL_MESSAGE_BOARD_PRECHECK
  if (NWC24Check(1) == NWC24_ERR_FULL) {
    return false;
  }
#endif
  const uint imageLimit = 0x13c80;
  if (height * width * 3 + imageLimit >= bufferSize) {
    return false;
  }
  const uint size =
      ODHEncodeRGB565(pixels, buffer, width, height, imageLimit, 100, buffer + imageLimit);
  if (size != 0) {
    return Send(buffer, size);
  }
  return false;
}

int CWiiMessageBoard::GetErrorCode() const { return -mErrorCode; }

const char* CWiiMessageBoard::GetErrorString() const {
  if (mError < 0 || mError >= kE_Count) {
    return nullptr;
  }
  return skErrorStrings[mError];
}

bool CWiiMessageBoard::Send(const uchar* image, uint size) {
  NWC24UserId user;
  if (CheckError(NWC24GetMyUserId(&user), "NWC24GetMyUserId()")) {
    return false;
  }
  NWC24MsgObj message;
  if (CheckError(NWC24InitMsgObj(&message, NWC24_MSGTYPE_WII_MENU), "NWC24InitMsgObj()")) {
    return false;
  }
  if (CheckError(NWC24SetMsgToId(&message, user), "NWC24SetMsgToId()")) {
    return false;
  }
  const rstl::wstring source(gpStringTable->GetStringByName(skScreenshotSource));
  if (CheckError(NWC24SetMsgAltName(&message, reinterpret_cast< const u16* >(source.data()),
                                    source.size() + 1),
                 "NWC24SetMsgAltName()")) {
    return false;
  }
  const rstl::wstring text(gpStringTable->GetStringByName(skScreenshotMessage));
  const int bytes = (text.size() + 1) * sizeof(u16);
  rstl::auto_ptr< u16 > textBuffer(rs_new u16[bytes]);
  for (int i = 0; i < bytes; ++i) {
    textBuffer.get()[i] = 0;
  }
  for (int i = 0; i < text.size(); ++i) {
    textBuffer.get()[i] = text.data()[i];
  }
  if (CheckError(NWC24SetMsgText(&message, reinterpret_cast< const char* >(textBuffer.get()), bytes,
                                 NWC24_UTF_16BE, NWC24_ENC_8BIT),
                 "NWC24SetMsgText()")) {
    return false;
  }
  if (CheckError(NWC24SetMsgMBNoReply(&message, true), "NWC24SetMsgMBNoReply()")) {
    return false;
  }
  if (CheckError(NWC24SetMsgAttached(&message, reinterpret_cast< const char* >(image), size,
                                     NWC24_IMG_WII_PICTURE),
                 "NWC24SetMsgAttached()")) {
    return false;
  }
  return !CheckError(NWC24CommitMsg(&message), "NWC24CommitMsg()");
}

bool CWiiMessageBoard::CheckError(int result, const char* operation) {
  if (result == NWC24_OK) {
    mError = kE_None;
    return false;
  }
  mErrorCode = NWC24GetErrorCode();
  if (mErrorCode == 0) {
    mErrorCode = -109999;
  }
  switch (result) {
  case NWC24_ERR_FATAL:
  case NWC24_ERR_NOMEM:
  case NWC24_ERR_INTERNAL_IPC:
    mError = kE_OtherFatalError;
    return true;
  case NWC24_ERR_FILE_BROKEN:
  case NWC24_ERR_INTERNAL_VF:
  case NWC24_ERR_FILE_EXISTS:
  case NWC24_ERR_NAND_CORRUPT:
  case NWC24_ERR_BROKEN:
    mError = kE_CorruptedFile;
    return true;
  case NWC24_ERR_OLD_SYSTEM:
    mError = kE_UpdateRequired;
    return true;
  case NWC24_ERR_DISABLED:
    mError = kE_Disabled;
    return true;
  case NWC24_ERR_NETWORK:
    mError = kE_InternetSettings;
    return true;
#if !RSTL_MESSAGE_BOARD_PRECHECK
  case NWC24_ERR_FULL:
    mError = kE_None;
    return false;
#endif
  default:
    mError = kE_Retry;
    return true;
  }
}
