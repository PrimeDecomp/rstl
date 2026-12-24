#include "Kyoto/CMemoryCardSys.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Alloc/Assert.hpp"
#include "Kyoto/Basics/CBasics.hpp"
#include "Kyoto/CCrc32.hpp"
#include "Kyoto/Graphics/CGraphicsPalette.hpp"
#include "Kyoto/Graphics/CTexture.hpp"
#include "Kyoto/MemoryCopy.hpp"

#include "dolphin/os/OSCache.h"

static inline uint CalculateCrc(const void* data, uint length) {
  return CCRC32::Calculate(data, length IF_NOT_RSTL_PRIME1(, 0xFFFFFFFF));
}

ECardResult SMemoryCardFileInfo::FileRead() {
  rstl::vector< uchar >& saveData = mSaveData;
  saveData = rstl::vector< uchar >();
  const uint size = mSaveFileData.size();
  const void* data = mSaveFileData.data();
  const uint crc = BE_SWAP(*static_cast< const uint* >(data));
  if (crc == CalculateCrc(static_cast< const uchar* >(data) + 4, size - 4)) {
    uint offset;
    ECardResult result = GetSaveDataOffset(offset);
    if (result != kCR_READY) {
      mSaveFileData = rstl::vector< uchar, rstl::aligned_allocator >();
      return result;
    }
    const uint saveSize = size - offset;
    saveData.assign(saveSize);
    (memcpy)(saveData.data(), static_cast< const uchar* >(data) + offset, saveSize);
    mSaveFileData = rstl::vector< uchar, rstl::aligned_allocator >();
    return kCR_READY;
  } else {
    mSaveFileData = rstl::vector< uchar, rstl::aligned_allocator >();
    return kCR_CRC_MISMATCH;
  }
}

#if RSTL_KYOTO_PROTO_STRIPPED_FUNCTIONS
// Guessed name; stripped from the link.
void CMemoryCardSys::PrintResult(ECardResult result) {
  rs_debugger_printf("CMemoryCardSys: ");
  switch (result) {
  case kCR_BUSY:
    rs_debugger_printf("Card is busy.\n");
    break;
  case kCR_WRONGDEVICE:
    rs_debugger_printf("Unrecognized device.\n");
    break;
  case kCR_NOCARD:
    rs_debugger_printf("No card present or unmounted card.\n");
    break;
  case kCR_NOFILE:
    rs_debugger_printf("File not found.\n");
    break;
  case kCR_IOERROR:
    rs_debugger_printf("Card is dirty or dead.\n");
    break;
  case kCR_BROKEN:
    rs_debugger_printf("Card file system is corrupted.\n");
    break;
  case kCR_EXIST:
    rs_debugger_printf("File already exists.\n");
    break;
  case kCR_NOENT:
    rs_debugger_printf("No more free directory entries.\n");
    break;
  case kCR_INSSPACE:
    rs_debugger_printf("Insufficient space.\n");
    break;
  case kCR_NOPERM:
    rs_debugger_printf("Permission denied.\n");
    break;
  case kCR_LIMIT:
    rs_debugger_printf("Size limit exceeded.\n");
    break;
  case kCR_NAMETOOLONG:
    rs_debugger_printf("Filename too long.\n");
    break;
  case kCR_ENCODING:
    rs_debugger_printf("Character encoding mismatch.\n");
    break;
  case kCR_CANCELED:
    rs_debugger_printf("User canceled operation.\n");
    break;
  case kCR_FATAL_ERROR:
    rs_debugger_printf("Programmer error.\n");
    break;
  case kCR_BAD_SECTOR_SIZE:
    rs_debugger_printf("Bad sector size.\n");
    break;
  case kCR_UNALIGNED_ADDRESS:
    rs_debugger_printf("Unaligned address.\n");
    break;
  case kCR_BAD_READ_SIZE:
    rs_debugger_printf("Bad read size.\n");
    break;
  default:
    rs_debugger_printf("\n");
    break;
  }
}
#endif

static int RoundUpCardSize(int size, int align) { return (size + align - 1) & ~(align - 1); }

CMemoryCardSys::CCardFileInfo::Icon::Icon(CAssetId id, int speed, CSimplePool& pool)
: mId(id), mSpeed(speed), mTex(pool.GetObj(SObjectTag('TXTR', id))) {
  const CTexture* pTexture = *mTex;
  const short width = pTexture->GetWidth();
  const short height = pTexture->GetHeight();
  RS_VERIFY_THROW(
      167, width == 32 && height == 32, false,
      CBasics::Stringize("Need icons size 32x32, got %dx%d for icon %x", width, height, mId));

  const ETexelFormat texFormat = pTexture->GetTexelFormat();
  RS_VERIFY_THROW(174, texFormat == kTexelFormat_RGB5A3 || texFormat == kTexelFormat_CI8, false,
                  CBasics::Stringize("Invalid texel format for icon texture (%d).", texFormat));

  if (texFormat == kTexelFormat_CI8) {
    const CGraphicsPalette* pPalette = pTexture->GetPalette();
    RS_VERIFY_THROW_DIRECT(178, pPalette->GetFormat() == kPaletteFormat_RGB5A3, false,
                           CBasics::Stringize("Invalid palette format for icon texture (%d).",
                                              pPalette->GetFormat()));
  }
}

CMemoryCardSys::EMemoryCardPort SMemoryCardFileInfo::GetFileCardPort() {
  return static_cast< CMemoryCardSys::EMemoryCardPort >(mFileInfo.chan);
}

int SMemoryCardFileInfo::GetFileNo() const { return mFileInfo.fileNo; }

CMemoryCardSys::CCardFileInfo::SSaveBlock::SSaveBlock() : mSequence(0), mCorrupted(false) {}

void CMemoryCardSys::CCardFileInfo::SSaveBlock::Check() {
  const uint* data = reinterpret_cast< const uint* >(mData.data());
  const uint crc = BE_SWAP(data[0]);
  mCorrupted = CalculateCrc(data + 1, mData.size() - 4) != crc;
  mSequence = BE_SWAP(data[1]);
}

#if RSTL_CARD_SAVE_BLOCKS
CMemoryCardSys::CCardFileInfo::CCardFileInfo(EMemoryCardPort port, const rstl::string& name)
: mBlockCount(0)
, mAlignedUserDataSize(0)
, mWriteBlock(0)
, mSequence(0)
, mState(kState_Standby)
, mWriteBothBlocks(false)
, mFileName(name)
, x38_(0)
, mBannerTex(kInvalidAssetId)
, mHeaderBuffer(kSupportedSectorSize, static_cast< uchar >(0), rstl::aligned_allocator())
, mSaveBlocks(2, SSaveBlock()) {
  mFileInfo.chan = port;
  mFileInfo.fileNo = -1;
}

CMemoryCardSys::CCardFileInfo::~CCardFileInfo() {
  if (mFileInfo.fileNo != -1) {
    CARDClose(&mFileInfo);
  }
}

ECardResult CMemoryCardSys::CCardFileInfo::Open() {
  const EMemoryCardPort port = GetPort();
  ECardResult result = static_cast< ECardResult >(CARDOpen(port, mFileName.data(), &mFileInfo));
  mFileInfo.chan = port;
  if (result == kCR_READY) {
    CardStat stat;
    ECardResult statResult = CMemoryCardSys::GetStatus(GetPort(), GetFileNo(), stat);
    if (statResult != kCR_READY) {
      RS_DEBUGGER_PRINT("Could not get file status: error code %d.  Possible programmer error?\n",
                        statResult);
      return statResult;
    }
    const int blocks = stat.GetFileLength() / kSupportedSectorSize;
    mBlockCount = (blocks - 1) / 2;
    mAlignedUserDataSize = mBlockCount * kSupportedSectorSize;
  }
  return result;
}

ECardResult CMemoryCardSys::CCardFileInfo::CreateFileSync() {
  mWriteBothBlocks = true;
  mAlignedUserDataSize = RoundUpCardSize(mUserDataWrite.size(), kSupportedSectorSize);
  mBlockCount = mAlignedUserDataSize / kSupportedSectorSize;
  const int size = GetTotalNumBlocks() * kSupportedSectorSize;
  return static_cast< ECardResult >(CARDCreate(GetPort(), mFileName.data(), size, &mFileInfo));
}

ECardResult CMemoryCardSys::CCardFileInfo::CreateFile() {
  mWriteBothBlocks = true;
  mAlignedUserDataSize = RoundUpCardSize(mUserDataWrite.size(), kSupportedSectorSize);
  mBlockCount = mAlignedUserDataSize / kSupportedSectorSize;
  const int size = GetTotalNumBlocks() * kSupportedSectorSize;
  return static_cast< ECardResult >(
      CARDCreateAsync(GetPort(), mFileName.data(), size, &mFileInfo, nullptr));
}

ECardResult CMemoryCardSys::CCardFileInfo::CloseFile() {
  const EMemoryCardPort port = GetPort();
  ECardResult result = static_cast< ECardResult >(CARDClose(&mFileInfo));
  mFileInfo.chan = port;
  return result;
}

ECardResult CMemoryCardSys::CCardFileInfo::FileRead() {
  RS_VERIFY_THROW(299, GetPort() != kCardPort_Invalid, false,
                  "Tried to read a file without opening it first");

  CardStat stat;
  ECardResult result = CMemoryCardSys::GetStatus(GetPort(), GetFileNo(), stat);
  if (result != kCR_READY) {
    RS_DEBUGGER_PRINT("Could not get file status: error code %d.  Possible programmer error?\n",
                      result);
    return result;
  }

  const uint fileLength = stat.GetFileLength();
  RS_VERIFY_THROW(311, fileLength == CMemoryCardSys::kSupportedSectorSize * GetTotalNumBlocks(), false,
                  "Unexpected file length on opened file!");

  mSaveBuffer = rstl::vector< uchar >();
  mHeaderBuffer.assign(kSupportedSectorSize, 0);
  mSaveBlocks[0].mData.assign(mAlignedUserDataSize, 0);
  SSaveBlock& second = mSaveBlocks[1];
  second.mData.assign(mAlignedUserDataSize, 0);

  result = static_cast< ECardResult >(
      CARDRead(&mFileInfo, mHeaderBuffer.data(), kSupportedSectorSize, 0));
  if (result != kCR_READY) {
    return result;
  }

  CheckHeader();
  mHeaderBuffer = rstl::vector< uchar, rstl::aligned_allocator >();

  result = static_cast< ECardResult >(CARDRead(&mFileInfo, mSaveBlocks.front().mData.data(),
                                               mAlignedUserDataSize, kSupportedSectorSize));
  if (result != kCR_READY) {
    return result;
  }

  result =
      static_cast< ECardResult >(CARDRead(&mFileInfo, second.mData.data(), mAlignedUserDataSize,
                                          mAlignedUserDataSize + kSupportedSectorSize));
  if (result != kCR_READY) {
    return result;
  }

  return ExtractUserData();
}

ECardResult CMemoryCardSys::CCardFileInfo::ReadSelfAsync() {
  RS_VERIFY_THROW(360, GetPort() != kCardPort_Invalid, false,
                  "Tried to read a file without opening it first");

  CardStat stat;
  ECardResult result = CMemoryCardSys::GetStatus(GetPort(), GetFileNo(), stat);
  if (result != kCR_READY) {
    RS_DEBUGGER_PRINT("Could not get file status: error code %d.  Possible programmer error?\n",
                      result);
    return result;
  }

  const uint fileLength = stat.GetFileLength();
  RS_VERIFY_THROW(371, fileLength == CMemoryCardSys::kSupportedSectorSize * GetTotalNumBlocks(), false,
                  "Unexpected file length on opened file!");

  mSaveBuffer = rstl::vector< uchar >();
  mHeaderBuffer.assign(kSupportedSectorSize, 0);
  mSaveBlocks[0].mData.assign(mAlignedUserDataSize, 0);
  mSaveBlocks[1].mData.assign(mAlignedUserDataSize, 0);

  result = static_cast< ECardResult >(
      CARDRead(&mFileInfo, mHeaderBuffer.data(), kSupportedSectorSize, 0));
  if (result == kCR_READY) {
    RS_DEBUGGER_PRINT("ReadSelfAsync: Reading System Data.\n");
    mState = kState_Transferring;
  }
  return result;
}

ECardResult CMemoryCardSys::CCardFileInfo::TryCompleteRead() {
  if (mState == kState_Standby) {
    return kCR_READY;
  }
  ECardResult result = GetResultCode(GetPort());
  if (result != kCR_READY) {
    return result;
  }
  if (mState == kState_Transferring || mState == kState_Done) {
    if (mState == kState_Transferring && CheckHeader() != kCR_READY) {
      RS_DEBUGGER_PRINT("TryCompleteRead: Repairing corrupt system data.\n");
      BuildHeader();
      mState = kState_Done;
      void* data = mHeaderBuffer.data();
      DCStoreRange(data, kSupportedSectorSize);
      result = static_cast< ECardResult >(
          CARDWriteAsync(&mFileInfo, data, kSupportedSectorSize, 0, nullptr));
      if (result == kCR_READY) {
        return kCR_BUSY;
      }
      return result;
    } else {
      mHeaderBuffer = rstl::vector< uchar, rstl::aligned_allocator >();
      RS_DEBUGGER_PRINT("TryCompleteRead: Reading First User Data.\n");
      mState = kState_ReadingFirstBlock;
      result = static_cast< ECardResult >(CARDRead(&mFileInfo, mSaveBlocks[0].mData.data(),
                                                   mAlignedUserDataSize, kSupportedSectorSize));
      if (result == kCR_READY) {
        return kCR_BUSY;
      }
      return result;
    }
  } else if (mState == kState_ReadingFirstBlock) {
    RS_DEBUGGER_PRINT("TryCompleteRead: Reading Second User Data.\n");
    mState = kState_ReadingData1;
    result = static_cast< ECardResult >(CARDRead(&mFileInfo, mSaveBlocks[1].mData.data(),
                                                 mAlignedUserDataSize,
                                                 mAlignedUserDataSize + kSupportedSectorSize));
    if (result == kCR_READY) {
      return kCR_BUSY;
    }
    return result;
  } else {
    RS_VERIFY_THROW_DIRECT(476, mState == kState_ReadingData1, false,
                           CBasics::Stringize("Unexpected state %d", mState));
    return ExtractUserData();
  }
}

ECardResult CMemoryCardSys::CCardFileInfo::WriteFileSync() {
  RS_VERIFY_THROW(486, GetPort() != kCardPort_Invalid, false,
                  "Tried to read a file without opening it first");

  BuildWriteBuffers();
  if (mWriteBothBlocks) {
    BuildHeader();
    void* header = mHeaderBuffer.data();
    DCStoreRange(header, kSupportedSectorSize);
    ECardResult headerResult =
        static_cast< ECardResult >(CARDWrite(&mFileInfo, header, kSupportedSectorSize, 0));
    if (headerResult != kCR_READY) {
      return headerResult;
    }
  }

  const int offset = mWriteBlock * mAlignedUserDataSize + kSupportedSectorSize;
  void* data = mSaveBlocks[mWriteBlock].mData.data();
  DCStoreRange(data, mAlignedUserDataSize);
  ECardResult result =
      static_cast< ECardResult >(CARDWrite(&mFileInfo, data, mAlignedUserDataSize, offset));
  mSaveBlocks[mWriteBlock].mData = rstl::vector< uchar, rstl::aligned_allocator >();
  if (result == kCR_READY) {
    CardStat stat;
    ECardResult statusResult = GetStatus(stat);
    if (statusResult != kCR_READY) {
      return statusResult;
    }
    const ECardResult setResult = SetStatusSync(GetPort(), GetFileNo(), stat);
    if (setResult != kCR_READY) {
      RS_DEBUGGER_PRINT("Could not set file status: error code %d.  Possible programmer error?\n",
                        setResult);
    }
    return setResult;
  } else {
    return result;
  }
}

ECardResult CMemoryCardSys::CCardFileInfo::WriteBlock(int slot) {
  const int offset = slot * mAlignedUserDataSize + kSupportedSectorSize;
  void* data = mSaveBlocks[mWriteBlock].mData.data();
  DCStoreRange(data, mAlignedUserDataSize);
  return static_cast< ECardResult >(
      CARDWriteAsync(&mFileInfo, data, mAlignedUserDataSize, offset, nullptr));
}

ECardResult CMemoryCardSys::CCardFileInfo::WriteSelfAsync() {
  RS_VERIFY_THROW(549, GetPort() != kCardPort_Invalid, false,
                  "Tried to read a file without opening it first");

  ECardResult result;
  BuildWriteBuffers();
  if (mWriteBothBlocks) {
    BuildHeader();
    void* data = mHeaderBuffer.data();
    DCStoreRange(data, kSupportedSectorSize);
    result = static_cast< ECardResult >(
        CARDWriteAsync(&mFileInfo, data, kSupportedSectorSize, 0, nullptr));
    mState = kState_WritingHeader;
    RS_DEBUGGER_PRINT("WriteSelfAsync: Writing System Data.\n");
    return result;
  } else {
    result = WriteBlock(mWriteBlock);
    RS_DEBUGGER_PRINT("WriteSelfAsync: Writing User Data.\n");
    mState = kState_WritingBlock;
    return result;
  }
}

ECardResult CMemoryCardSys::CCardFileInfo::TryCompleteWrite() {
  if (mState == kState_Standby) {
    return kCR_READY;
  }
  ECardResult result = GetResultCode(GetPort());
  if (result != kCR_READY) {
    return result;
  }
  if (mState == kState_WritingHeader) {
    mState = mWriteBothBlocks ? kState_WritingBothBlocks : kState_WritingBlock;
    result = WriteBlock(mWriteBlock);
    RS_DEBUGGER_PRINT("TryCompleteWrite: Writing User Data.\n");
    if (result == kCR_READY) {
      return kCR_BUSY;
    }
    return result;
  } else if (mState == kState_WritingBothBlocks) {
    mState = kState_WritingBlock;
    const ECardResult result = WriteBlock(1 - mWriteBlock);
    RS_DEBUGGER_PRINT("TryCompleteWrite: Writing initial backup user Data.\n");
    if (result == kCR_READY) {
      return kCR_BUSY;
    }
    return result;
  } else if (mState == kState_WritingBlock) {
    mState = kState_WritingStatus;
    RS_DEBUGGER_PRINT("TryCompleteWrite: Writing Status.\n");
    CardStat stat;
    result = GetStatus(stat);
    if (result != kCR_READY) {
      return result;
    }
    result = SetStatus(GetPort(), GetFileNo(), stat);
    if (result == kCR_READY) {
      return kCR_BUSY;
    }
    RS_DEBUGGER_PRINT("Could not set file status: error code %d.  Possible programmer error?\n",
                      result);
    return result;
  } else {
    RS_VERIFY_THROW_DIRECT(689, mState == kState_WritingStatus, false,
                           CBasics::Stringize("Unexpected state %d", mState));
    mState = kState_Standby;
    return kCR_READY;
  }
}
#endif

CMemoryCardSys::EMemoryCardPort CMemoryCardSys::CCardFileInfo::GetPort() {
  return static_cast< EMemoryCardPort >(mFileInfo.chan);
}

int CMemoryCardSys::CCardFileInfo::GetFileNo() { return mFileInfo.fileNo; }

ECardResult SMemoryCardFileInfo::GetSaveDataOffset(uint& offOut) {
  CardStat stat;
  ECardResult result = CMemoryCardSys::GetStatus(GetFileCardPort(), GetFileNo(), stat);
  if (result != kCR_READY) {
    offOut = -1;
    return result;
  }
  offOut = 4;
  offOut += 64;
  const int bannerFormat = stat.GetBannerFormat();
  if (bannerFormat == CARD_STAT_BANNER_C8) {
    offOut += 3584;
  } else if (bannerFormat == CARD_STAT_BANNER_RGB5A3) {
    offOut += 6144;
  }
  bool palette = false;
  int idx = 0;
  int format = stat.GetIconFormat(idx);
  while (format != CARD_STAT_ICON_NONE) {
    if (format == CARD_STAT_ICON_C8) {
      palette = true;
      offOut += 1024;
    } else {
      offOut += 2048;
    }
    ++idx;
    format = stat.GetIconFormat(idx);
  }
  if (palette) {
    offOut += 512;
  }
  return kCR_READY;
}

#if RSTL_CARD_SAVE_BLOCKS
int CMemoryCardSys::CCardFileInfo::GetTotalNumBlocks() { return 2 * mBlockCount + 1; }
#endif

void CMemoryCardSys::CCardFileInfo::ResetBannerAndIcons() {
  mComment = rstl::string();
  mBannerTex = kInvalidAssetId;
  mBannerTok = rstl::optional_object< TLockedToken< CTexture > >();
  mIconToks = rstl::reserved_vector< Icon, 8 >();
}

#if RSTL_CARD_SAVE_BLOCKS
void CMemoryCardSys::CCardFileInfo::SetComment(const rstl::string& comment) { mComment = comment; }

void CMemoryCardSys::CCardFileInfo::LockBannerToken(CAssetId bannerTxtr, CSimplePool& pool) {
  mBannerTex = bannerTxtr;
  mBannerTok = TLockedToken< CTexture >(pool.GetObj(SObjectTag('TXTR', mBannerTex)));

  const CTexture* pTexture = *mBannerTok.data();
  const short width = pTexture->GetWidth();
  const short height = pTexture->GetHeight();
  RS_VERIFY_THROW(746, width == 96 && height == 32, false,
                  CBasics::Stringize("Need banner size 96x32, got %dx%d for banner %x", width,
                                     height, mBannerTex));

  const ETexelFormat texFormat = pTexture->GetTexelFormat();
  RS_VERIFY_THROW(753, texFormat == kTexelFormat_RGB5A3 || texFormat == kTexelFormat_CI8, false,
                  CBasics::Stringize("Invalid texel format for banner texture (%d).", texFormat));

  if (texFormat == kTexelFormat_CI8) {
    const CGraphicsPalette* pPalette = pTexture->GetPalette();
    RS_VERIFY_THROW_DIRECT(757, pPalette->GetFormat() == kPaletteFormat_RGB5A3, false,
                           CBasics::Stringize("Invalid palette format for banner texture (%d).",
                                              pPalette->GetFormat()));
  }
}

void CMemoryCardSys::CCardFileInfo::LockIconToken(CAssetId iconTxtr, int speed, CSimplePool& pool) {
  mIconToks.push_back(Icon(iconTxtr, speed, pool));
}

#if RSTL_KYOTO_CARD_ICON_FORMAT_ENUM
// Guessed names.
enum EIconFormat { kIF_C8 = CARD_STAT_ICON_C8, kIF_RGB5A3 = CARD_STAT_ICON_RGB5A3 };
#endif

ECardResult CMemoryCardSys::CCardFileInfo::GetStatus(CardStat& stat) {
  ECardResult result = CMemoryCardSys::GetStatus(GetPort(), GetFileNo(), stat);
  if (result != kCR_READY) {
    RS_DEBUGGER_PRINT("Could not get file status: error code %d.  Possible programmer error?\n",
                      result);
    return result;
  }
  stat.SetCommentAddr(4);
  stat.SetIconAddr(68);
  int bannerFormat;
  if (mBannerTex == kInvalidAssetId) {
    bannerFormat = CARD_STAT_BANNER_NONE;
  } else if ((*mBannerTok.data())->GetTexelFormat() == kTexelFormat_RGB5A3) {
    bannerFormat = CARD_STAT_BANNER_RGB5A3;
  } else {
    bannerFormat = CARD_STAT_BANNER_C8;
  }
  stat.SetBannerFormat(bannerFormat);
  int i = 0;
#if RSTL_PRIME1
  for (; i < mIconToks.size(); ++i) {
#else
  const int count = mIconToks.size();
  for (; i < count; ++i) {
#endif
#if RSTL_KYOTO_CARD_ICON_FORMAT_ENUM
    stat.SetIconFormat(
        (*mIconToks[i].mTex)->GetTexelFormat() == kTexelFormat_RGB5A3 ? kIF_RGB5A3 : kIF_C8, i);
#else
    int format = CARD_STAT_ICON_C8;
    if ((*mIconToks[i].mTex)->GetTexelFormat() == kTexelFormat_RGB5A3) {
      format = CARD_STAT_ICON_RGB5A3;
    }
    stat.SetIconFormat(format, i);
#endif
    stat.SetIconSpeed(mIconToks[i].mSpeed, i);
  }
  if (i < 8) {
    stat.SetIconFormat(CARD_STAT_ICON_NONE, i);
    stat.SetIconSpeed(CARD_STAT_SPEED_END, i);
  }
  return kCR_READY;
}
#endif

void CMemoryCardSys::CCardFileInfo::WriteBannerData(COutputStream& out) RSTL_ECHOES_CONST {
  if (mBannerTex != kInvalidAssetId) {
    const CTexture& texture = ***mBannerTok;
    const ETexelFormat format = texture.GetTexelFormat();
    const void* data = texture.GetConstBitMapData(0);
    const uint size = format == kTexelFormat_RGB5A3 ? 6144 : 3072;
    out.Put(data, size);
    if (format == kTexelFormat_CI8) {
      out.Put(texture.GetPalette()->GetPaletteData(), 512);
    }
  }
}

void CMemoryCardSys::CCardFileInfo::WriteIconData(COutputStream& out) RSTL_ECHOES_CONST {
  const void* palette = nullptr;
  for (int i = 0; i < mIconToks.size(); ++i) {
    const CTexture& texture = **mIconToks[i].mTex;
    const ETexelFormat format = texture.GetTexelFormat();
    const void* data = texture.GetConstBitMapData(0);
    const uint size = format == kTexelFormat_RGB5A3 ? 2048 : 1024;
    out.Put(data, size);
    if (format == kTexelFormat_CI8) {
      palette = texture.GetPalette()->GetPaletteData();
    }
  }
  if (palette != nullptr) {
    out.Put(palette, 512);
  }
}

void CMemoryCardSys::CCardFileInfo::BuildCardBuffer() {
  const uint bannerSize = CalculateBannerDataSize();
  const uint totalSize = (bannerSize + mSaveBuffer.size() + 8191) & ~8191;
  mUserDataWrite.assign(totalSize);
  void* data = mUserDataWrite.data();
  {
    CMemoryStreamOut out(data, totalSize);
    out.WriteInt32(0);
    char comment[64];
    strncpy(comment, mComment.data(), sizeof(comment));
    out.Put(comment, sizeof(comment));
    WriteBannerData(out);
    WriteIconData(out);
  }
  (memcpy)(mUserDataWrite.data() + bannerSize, mSaveBuffer.data(), mSaveBuffer.size());
  *static_cast< uint* >(data) = CalculateCrc(static_cast< const uchar* >(data) + 4, totalSize - 4);
#if NONMATCHING
  *static_cast< uint* >(data) = CBasics::SwapBytes(*static_cast< uint* >(data));
#endif
  mSaveBuffer = rstl::vector< uchar >();
}

uint CMemoryCardSys::CCardFileInfo::CalculateTotalDataSize() {
  const uint saveSize = mSaveBuffer.size();
  uint totalSize = CalculateBannerDataSize();
  totalSize += saveSize;
  return (totalSize + 8191) & ~8191;
}

uint CMemoryCardSys::CCardFileInfo::CalculateBannerDataSize() {
  uint size = 68;
  if (mBannerTex != kInvalidAssetId) {
    if ((*mBannerTok)->GetTexelFormat() == kTexelFormat_RGB5A3) {
      size = 6212;
    } else {
      size = 3652;
    }
  }
  bool palette = false;
  for (int i = 0; i < mIconToks.size(); ++i) {
    if (mIconToks[i].mTex->GetTexelFormat() == kTexelFormat_RGB5A3) {
      size += 2048;
    } else {
      size += 1024;
      palette = true;
    }
  }
  if (palette) {
    size += 512;
  }
  return size;
}

#if RSTL_CARD_SAVE_BLOCKS
void CMemoryCardSys::CCardFileInfo::BuildHeader() {
  mHeaderBuffer.assign(kSupportedSectorSize);
  uint* data = reinterpret_cast< uint* >(mHeaderBuffer.data());
  {
    CMemoryStreamOut out(data, kSupportedSectorSize);
    out.WriteInt32(0);
    char comment[64];
    strncpy(comment, mComment.data(), sizeof(comment));
    out.Put(comment, sizeof(comment));
    WriteBannerData(out);
    WriteIconData(out);
  }
  data[0] = BE_SWAP(CalculateCrc(data + 1, kSupportedSectorSize - 4));
}

void CMemoryCardSys::CCardFileInfo::BuildWriteBuffers() {
  SSaveBlock& slot = mSaveBlocks[mWriteBlock];
  slot.mData.assign(mAlignedUserDataSize, 0);
  uint* data = reinterpret_cast< uint* >(slot.mData.data());
  RS_VERIFY_THROW_DIRECT(899, mUserDataWrite.size() <= ( mAlignedUserDataSize - kHeaderSize ), false,
                         "User data too big for allocated mem card space!");

  (memcpy)(data + 2, mUserDataWrite.data(), mUserDataWrite.size());
  data[1] = BE_SWAP(mSequence);
  data[0] = BE_SWAP(CalculateCrc(data + 1, mAlignedUserDataSize - 4));
  RS_DEBUGGER_PRINT("BuildWriteBuffers: Using Write Index %d, Write Toggle Bit %d.\n", mWriteBlock,
                    mSequence);
  mUserDataWrite = TCardFileBuffer();
}

ECardResult CMemoryCardSys::CCardFileInfo::ExtractUserData() {
  mSaveBlocks[0].Check();
  mSaveBlocks[1].Check();
  SSaveBlock& slotA = mSaveBlocks[0];
  SSaveBlock& slotB = mSaveBlocks[1];

  ECardResult result = kCR_READY;
  int readIndex = -1;
  if (slotA.mCorrupted) {
    if (slotB.mCorrupted) {
      RS_DEBUGGER_PRINT("ExtractUserData: Both User Areas Corrupted.\n");
      result = kCR_CRC_MISMATCH;
    } else {
      mSequence = slotB.mSequence;
      readIndex = 1;
      RS_DEBUGGER_PRINT("ExtractUserData: First User Area Corrupted.  Next Write index %d, next "
                        "Write Toggle Bit %d\n",
                        0, mSequence);
    }
  } else if (slotB.mCorrupted) {
    mSequence = 1 - slotA.mSequence;
    readIndex = 0;
    RS_DEBUGGER_PRINT("ExtractUserData: Second User Area Corrupted.  Next Write index %d, next "
                      "Write Toggle Bit %d\n",
                      1, mSequence);
  } else {
    readIndex = slotA.mSequence ^ slotB.mSequence;
    RS_VERIFY_THROW(970, readIndex == 0 || readIndex == 1, false,
                    CBasics::Stringize("Unexpected readIndex %d", readIndex));
    mSequence = readIndex == 0 ? 1 - slotA.mSequence : slotB.mSequence;
    RS_DEBUGGER_PRINT("ExtractUserData: Both User Areas Okay.  Read Toggle Bits (%d,%d) -> Read "
                      "Index %d.  Next Write index %d, next Write Toggle Bit %d\n",
                      slotA.mSequence, slotB.mSequence, readIndex, 1 - readIndex, mSequence);
  }

  rstl::vector< uchar >& loadedData = SaveBuffer();
  loadedData = rstl::vector< uchar >();
  if (readIndex != -1) {
    mWriteBlock = 1 - readIndex;
    const int size = mAlignedUserDataSize - kHeaderSize;
    loadedData.assign(size);
    (memcpy)(loadedData.data(), mSaveBlocks[readIndex].mData.data() + kHeaderSize, size);
  }
  slotA.mData = rstl::vector< uchar, rstl::aligned_allocator >();
  slotB.mData = rstl::vector< uchar, rstl::aligned_allocator >();
  return result;
}

ECardResult CMemoryCardSys::CCardFileInfo::CheckHeader() {
  const uint* data = reinterpret_cast< const uint* >(mHeaderBuffer.data());
  const uint crc = BE_SWAP(data[0]);
  return crc == CalculateCrc(data + 1, kSupportedSectorSize - 4) ? kCR_READY : kCR_CRC_MISMATCH;
}
#endif

uint CardStat::GetFileLength() { return mStat.length; }

int CardStat::GetTime() const { return mStat.time; }

int CardStat::GetBannerFormat() { return CARDGetBannerFormat(&mStat); }

int CardStat::GetIconFormat(int idx) { return CARDGetIconFormat(&mStat, idx); }

int CardStat::GetCommentAddr() const { return mStat.commentAddr; }

void CardStat::SetBannerFormat(int format) { CARDSetBannerFormat(&mStat, format); }

void CardStat::SetIconFormat(int format, int idx) { CARDSetIconFormat(&mStat, idx, format); }

void CardStat::SetIconSpeed(int speed, int idx) { CARDSetIconSpeed(&mStat, idx, speed); }

void CardStat::SetIconAddr(int addr) { CARDSetIconAddress(&mStat, addr); }

void CardStat::SetCommentAddr(int addr) { CARDSetCommentAddress(&mStat, addr); }

#if !RSTL_CARD_SAVE_BLOCKS
void CMemoryCardSys::CCardFileInfo::SetComment(const rstl::string& comment) { mComment = comment; }
#endif

CMemoryCardSys::CMemoryCardSys(IF_TARGET_PC(const char* game, const char* maker)) {
  Initialize(IF_TARGET_PC(game, maker));
  mIsCardSysExists = true;
}

void CMemoryCardSys::Initialize(IF_TARGET_PC(const char* game, const char* maker)) {
  if (!mIsInitialized) {
#if TARGET_PC
    CARDSetLoadType(CARD_RAWIMAGE);
    // CARDDetectDolphin(-1);
    CARDInit(game, maker);
#else
    CARDInit();
#endif
    mIsInitialized = true;
  }
}

CMemoryCardSys::~CMemoryCardSys() {
  mIsCardSysExists = false;
  FreeCardWorkArea(kCS_SlotA);
  FreeCardWorkArea(kCS_SlotB);
}

ProbeResults CMemoryCardSys::IsMemoryCardInserted(EMemoryCardPort port) {
  ProbeResults result;
  result.mError =
      static_cast< ECardResult >(CARDProbeEx(port, &result.mCardSize, &result.mSectorSize));
  return result;
}

ECardResult CMemoryCardSys::GetResultCode(int port) {
  return static_cast< ECardResult >(CARDGetResultCode(port));
}

ECardResult CMemoryCardSys::MountCardSync(EMemoryCardPort port) {
  return static_cast< ECardResult >(CARDMount(port, AllocCardWorkArea(port), nullptr));
}

ECardResult CMemoryCardSys::MountCard(EMemoryCardPort port) {
  return static_cast< ECardResult >(
      CARDMountAsync(port, AllocCardWorkArea(port), nullptr, nullptr));
}

ECardResult CMemoryCardSys::UnmountCard(EMemoryCardPort port) {
  ECardResult result = static_cast< ECardResult >(CARDUnmount(port));
  FreeCardWorkArea(port);
  return result;
}

ECardResult CMemoryCardSys::FormatCardSync(EMemoryCardPort port) {
  return static_cast< ECardResult >(CARDFormat(port));
}

ECardResult CMemoryCardSys::FormatCard(EMemoryCardPort port) {
  return static_cast< ECardResult >(
      IF_TARGET_PC_OR(CARDFormat, CARDFormatAsync)(port IF_NOT_TARGET_PC(, nullptr)));
}

ECardResult CMemoryCardSys::GetNumFreeBytes(EMemoryCardPort port, uint& freeBytes,
                                            uint& freeFiles) {
  s32 bytes;
  s32 files;
  ECardResult result = static_cast< ECardResult >(CARDFreeBlocks(port, &bytes, &files));
  freeBytes = bytes;
  freeFiles = files;
  return result;
}

#if !RSTL_CARD_SAVE_BLOCKS
SMemoryCardFileInfo::SMemoryCardFileInfo(int cardPort, const rstl::string& name) : mName(name) {
  mFileInfo.chan = cardPort;
  mFileInfo.fileNo = -1;
}

CMemoryCardSys::CCardFileInfo::CCardFileInfo(EMemoryCardPort port, const rstl::string& name)
: mState(kState_Standby), mFileName(name), x38_(0), mBannerTex(kInvalidAssetId) {
  mFileInfo.chan = port;
  mFileInfo.fileNo = -1;
}

void CMemoryCardSys::CCardFileInfo::LockBannerToken(CAssetId bannerTxtr, CSimplePool& pool) {
  mBannerTex = bannerTxtr;
  mBannerTok = TLockedToken< CTexture >(pool.GetObj(SObjectTag('TXTR', mBannerTex)));
}

void CMemoryCardSys::CCardFileInfo::LockIconToken(CAssetId iconTxtr, int speed, CSimplePool& pool) {
  mIconToks.push_back(Icon(iconTxtr, speed, pool));
}
#endif

ECardResult SMemoryCardFileInfo::Open() {
  return static_cast< ECardResult >(CARDOpen(GetFileCardPort(), mName.data(), &mFileInfo));
}

#if !RSTL_CARD_SAVE_BLOCKS
ECardResult CMemoryCardSys::CCardFileInfo::CreateFile() {
  const uint size = CalculateTotalDataSize();
  return static_cast< ECardResult >(
      CARDCreateAsync(GetPort(), mFileName.data(), size, &mFileInfo, nullptr));
}
#endif

ECardResult CMemoryCardSys::DeleteFile(EMemoryCardPort port, const rstl::string& name) {
#if RSTL_KYOTO_CARD_SYNC_IO
  return static_cast< ECardResult >(CARDDelete(port, name.data()));
#else
  return static_cast< ECardResult >(CARDDeleteAsync(port, name.data(), nullptr));
#endif
}

ECardResult CMemoryCardSys::FastDeleteFile(EMemoryCardPort port, int fileNo) {
  return static_cast< ECardResult >(CARDFastDeleteAsync(port, fileNo, nullptr));
}

ECardResult SMemoryCardFileInfo::Close() {
  const CMemoryCardSys::EMemoryCardPort port = GetFileCardPort();
  ECardResult result = static_cast< ECardResult >(CARDClose(&mFileInfo));
  mFileInfo.chan = port;
  return result;
}

#if !RSTL_CARD_SAVE_BLOCKS
ECardResult CMemoryCardSys::CCardFileInfo::CloseFile() {
  const EMemoryCardPort port = GetPort();
  ECardResult result = static_cast< ECardResult >(CARDClose(&mFileInfo));
  mFileInfo.chan = port;
  return result;
}
#endif

ECardResult CMemoryCardSys::Rename(EMemoryCardPort port, const rstl::string& oldName,
                                   const rstl::string& newName) {
  return static_cast< ECardResult >(CARDRenameAsync(port, oldName.data(), newName.data(), nullptr));
}

ECardResult CMemoryCardSys::CheckCard(EMemoryCardPort port) {
  return static_cast< ECardResult >(CARDCheckAsync(port, nullptr));
}

#if !RSTL_CARD_SAVE_BLOCKS
ECardResult CMemoryCardSys::CCardFileInfo::WriteSelfAsync() {
  BuildCardBuffer();
  void* data = mUserDataWrite.data();
  const int size = mUserDataWrite.size();
  DCStoreRange(data, size);
  ECardResult result =
      static_cast< ECardResult >(CARDWriteAsync(&mFileInfo, data, size, 0, nullptr));
  mState = kState_Transferring;
  return result;
}

ECardResult CMemoryCardSys::CCardFileInfo::TryCompleteWrite() {
  if (mState == kState_Standby) {
    return kCR_READY;
  } else if (mState == kState_Transferring) {
    ECardResult result = GetResultCode(GetPort());
    if (result != kCR_BUSY) {
      mUserDataWrite = TCardFileBuffer();
    }
    if (result != kCR_READY) {
      return result;
    }
    mState = kState_Done;
    CardStat stat;
    result = GetStatus(stat);
    if (result != kCR_READY) {
      return result;
    }
    result = SetStatus(GetPort(), GetFileNo(), stat);
    if (result == kCR_READY) {
      return kCR_BUSY;
    }
    return result;
  } else {
    ECardResult result = GetResultCode(GetPort());
    if (result != kCR_READY) {
      return result;
    }
    mState = kState_Standby;
    return kCR_READY;
  }
}

ECardResult CMemoryCardSys::CCardFileInfo::GetStatus(CardStat& stat) {
  ECardResult result = CMemoryCardSys::GetStatus(GetPort(), GetFileNo(), stat);
  if (result != kCR_READY) {
    return result;
  }
  stat.SetCommentAddr(4);
  stat.SetIconAddr(68);
  int bannerFormat;
  if (mBannerTex == kInvalidAssetId) {
    bannerFormat = CARD_STAT_BANNER_NONE;
  } else if ((*mBannerTok)->GetTexelFormat() == kTexelFormat_RGB5A3) {
    bannerFormat = CARD_STAT_BANNER_RGB5A3;
  } else {
    bannerFormat = CARD_STAT_BANNER_C8;
  }
  stat.SetBannerFormat(bannerFormat);
  int i = 0;
  for (; i < mIconToks.size(); ++i) {
    int format = CARD_STAT_ICON_C8;
    if (mIconToks[i].mTex->GetTexelFormat() == kTexelFormat_RGB5A3) {
      format = CARD_STAT_ICON_RGB5A3;
    }
    stat.SetIconFormat(format, i);
    stat.SetIconSpeed(mIconToks[i].mSpeed, i);
  }
  if (i < 8) {
    stat.SetIconFormat(CARD_STAT_ICON_NONE, i);
    stat.SetIconSpeed(CARD_STAT_SPEED_END, i);
  }
  return kCR_READY;
}

ECardResult SMemoryCardFileInfo::StartRead() {
  CardStat stat;
  ECardResult result = CMemoryCardSys::GetStatus(GetFileCardPort(), GetFileNo(), stat);
  if (result != kCR_READY) {
    return result;
  }
  const uint size = stat.GetFileLength();
  mSaveData = rstl::vector< uchar >();
  mSaveFileData.assign(size);
  return static_cast< ECardResult >(
      CARDReadAsync(&mFileInfo, mSaveFileData.data(), size, 0, nullptr));
}
#endif

ECardResult SMemoryCardFileInfo::TryFileRead() {
  ECardResult result = CMemoryCardSys::GetResultCode(GetFileCardPort());
  if (result != kCR_READY) {
    return result;
  }
  return FileRead();
}

ECardResult CMemoryCardSys::GetSerialNo(EMemoryCardPort port, long long& serialOut) {
  return static_cast< ECardResult >(CARDGetSerialNo(port, reinterpret_cast< u64* >(&serialOut)));
}

ECardResult CMemoryCardSys::GetStatus(EMemoryCardPort port, int fileNo, CardStat& statOut) {
  CARDStat stat;
  ECardResult result = static_cast< ECardResult >(CARDGetStatus(port, fileNo, &stat));
  memcpy(&statOut.mStat, &stat, sizeof(stat));
  return result;
}

ECardResult CMemoryCardSys::SetStatusSync(EMemoryCardPort port, int fileNo, const CardStat& stat) {
  return static_cast< ECardResult >(
      CARDSetStatus(port, fileNo, const_cast< CARDStat* >(&stat.mStat)));
}

ECardResult CMemoryCardSys::SetStatus(EMemoryCardPort port, int fileNo, const CardStat& stat) {
  return static_cast< ECardResult >(
      CARDSetStatusAsync(port, fileNo, const_cast< CARDStat* >(&stat.mStat), nullptr));
}

bool CMemoryCardSys::mIsInitialized;
bool CMemoryCardSys::mIsCardSysExists;
bool CMemoryCardSys::mIsCardBusy;
rstl::vector< char, rstl::aligned_allocator > CMemoryCardSys::mWorkAreaA;
rstl::vector< char, rstl::aligned_allocator > CMemoryCardSys::mWorkAreaB;

rstl::vector< char, rstl::aligned_allocator >&
CMemoryCardSys::WorkAreaVector(EMemoryCardPort port) {
  switch (port) {
  case kCS_SlotA:
    return mWorkAreaA;
  case kCS_SlotB:
    return mWorkAreaB;
  default:
    RS_VERIFY_FAILURE(1306, "false", "false", "Invalid memory card port");
    return mWorkAreaA;
  }
}

char* CMemoryCardSys::AllocCardWorkArea(EMemoryCardPort port) {
  TCardWorkArea& area = WorkAreaVector(port);
  area.resize(0xa000);
  char* data = area.data();
  DCInvalidateRange(data, area.size());
  return data;
}

void CMemoryCardSys::FreeCardWorkArea(EMemoryCardPort port) {
  TCardWorkArea& area = WorkAreaVector(port);
  area = TCardWorkArea();
}
