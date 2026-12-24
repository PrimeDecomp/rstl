#ifndef _CMEMORYCARDSYS
#define _CMEMORYCARDSYS
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "string.h"
#include "rstl/types.h"

#include "Kyoto/CSimplePool.hpp"
#include "Kyoto/Streams/CMemoryStreamOut.hpp"
#include "Kyoto/TToken.hpp"
#include "Kyoto/Platform.h"

#include "dolphin/card.h"
#include "rstl/optional_object.hpp"
#include "rstl/reserved_vector.hpp"
#include "rstl/string.hpp"
#include "rstl/vector.hpp"

#define RSTL_CARD_SAVE_BLOCKS (RSTL_VERSION >= RSTL_GM8P_00)

#if !RSTL_CARD_SAVE_BLOCKS
typedef rstl::vector< uchar, rstl::aligned_allocator > TCardFileBuffer;
#endif

typedef rstl::vector< char, rstl::aligned_allocator > TCardWorkArea;

class CTexture;

// Dolphin SDK result codes, with Retro's CRC mismatch extension.
enum ECardResult {
  kCR_CRC_MISMATCH = -1003, /* Extension enum for Retro's CRC check */
#if RSTL_KYOTO_PROTO_STRIPPED_FUNCTIONS
  kCR_BAD_READ_SIZE = -1002,     // Guessed name and value
  kCR_UNALIGNED_ADDRESS = -1001, // Guessed name and value
  kCR_BAD_SECTOR_SIZE = -1000,   // Guessed name and value
  kCR_CANCELED = -14,
  kCR_LIMIT = -11,
  kCR_NOPERM = -10,
#endif
  kCR_FATAL_ERROR = -128,
  kCR_ENCODING = -13,
  kCR_NAMETOOLONG = -12,
  kCR_INSSPACE = -9,
  kCR_NOENT = -8,
  kCR_EXIST = -7,
  kCR_BROKEN = -6,
  kCR_IOERROR = -5,
  kCR_NOFILE = -4,
  kCR_NOCARD = -3,
  kCR_WRONGDEVICE = -2,
  kCR_BUSY = -1,
  kCR_READY = 0
};

struct ProbeResults {
  ECardResult mError;
  s32 mCardSize;   /* in megabits */
  s32 mSectorSize; /* in bytes */
};

struct CardStat {
  CARDStat mStat;

  CardStat() { memset(this, 0, sizeof(CardStat)); }

  uint GetFileLength();
  int GetTime() const;
  int GetCommentAddr() const;
  int GetBannerFormat();
  int GetIconFormat(int idx);

  void SetBannerFormat(int format);
  void SetIconFormat(int format, int idx);
  void SetIconSpeed(int speed, int idx);
  void SetIconAddr(int addr);
  void SetCommentAddr(int addr);
};
CHECK_SIZEOF(CardStat, 0x6C);

class CMemoryCardSys {
public:
  enum EMemoryCardPort { kCardPort_Invalid = -1, kCS_SlotA, kCS_SlotB };

  static const int kSupportedSectorSize = 0x2000;

#if RSTL_VERSION == RSTL_GM8EAB_00
  struct CCardFileInfo {
    CARDFileInfo mFileInfo;
  };

  struct CCardFileStatus {
    CARDStat mStat;

    CCardFileStatus() { memset(this, 0, sizeof(CCardFileStatus)); }
    uint GetFileLength() const;
  };
#else
  class CCardFileInfo {
    struct Icon {
      CAssetId mId;
      int mSpeed;
      TLockedToken< CTexture > mTex;

      Icon(CAssetId id, int speed, CSimplePool& pool);
    };

    enum EStatus {
      kState_Standby,
      kState_Transferring,
      kState_Done,
      kState_ReadingFirstBlock,
      kState_ReadingData1,
      kState_WritingHeader,
      kState_WritingBlock,
      kState_WritingBothBlocks,
      kState_WritingStatus
    };

    struct SSaveBlock {
      int mSequence;
      bool mCorrupted;
      rstl::vector< uchar, rstl::aligned_allocator > mData;

      SSaveBlock();
      void Check();
    };

    enum { kHeaderSize = 8 };

#if RSTL_CARD_SAVE_BLOCKS
    typedef rstl::vector< uchar > TCardFileBuffer;

    int mBlockCount;
    int mAlignedUserDataSize;
    int mWriteBlock;
    int mSequence;
#endif
    EStatus mState;
#if RSTL_CARD_SAVE_BLOCKS
    bool mWriteBothBlocks;
#endif
    CARDFileInfo mFileInfo;
    rstl::string mFileName;
    rstl::string mComment;
    int x38_;
    CAssetId mBannerTex;
    rstl::optional_object< TLockedToken< CTexture > > mBannerTok;
    rstl::reserved_vector< Icon, 8 > mIconToks;
#if RSTL_CARD_SAVE_BLOCKS
    rstl::vector< uchar, rstl::aligned_allocator > mHeaderBuffer;
    rstl::reserved_vector< SSaveBlock, 2 > mSaveBlocks;
#endif
    rstl::vector< uchar > mSaveBuffer;
    TCardFileBuffer mUserDataWrite;

  public:
    CCardFileInfo(EMemoryCardPort port, const rstl::string& name);
    ~CCardFileInfo();

    void SetComment(const rstl::string& comment);
    void ResetBannerAndIcons();
    void LockBannerToken(CAssetId bannerTxtr, CSimplePool& pool);
    void LockIconToken(CAssetId iconTxtr, int speed, CSimplePool& pool);

    ECardResult Open();
    ECardResult CreateFile();
    ECardResult CreateFileSync(); // Guessed name
    ECardResult CloseFile();
    ECardResult ReadSelfAsync();
    ECardResult TryCompleteRead();
    ECardResult FileRead();
    ECardResult ExtractUserData();
    ECardResult CheckHeader();
    ECardResult WriteSelfAsync();
    ECardResult WriteFileSync(); // Guessed name
    ECardResult WriteBlock(int index);
    ECardResult TryCompleteWrite();
    ECardResult GetStatus(CardStat& stat);
    EMemoryCardPort GetPort();
    int GetFileNo();
    int GetTotalNumBlocks();
    uint CalculateBannerDataSize();
    uint CalculateTotalDataSize();
    void BuildCardBuffer();
    void BuildHeader();
    void BuildWriteBuffers();
    void WriteBannerData(COutputStream& out) RSTL_ECHOES_CONST;
    void WriteIconData(COutputStream& out) RSTL_ECHOES_CONST;

    bool IsRepairingHeader() const { return mState == kState_Done; }
    rstl::vector< uchar >& SaveBuffer() { return mSaveBuffer; }
    TCardFileBuffer& CardBuffer() { return mUserDataWrite; }
    CMemoryStreamOut BeginMemoryOut(uint sz);
  };
#endif

  CMemoryCardSys(IF_TARGET_PC(const char* game, const char* maker));
  ~CMemoryCardSys();

#if RSTL_VERSION == RSTL_GM8EAB_00
  ECardResult MountCard(EMemoryCardPort port);
  ECardResult UnmountCard(EMemoryCardPort port);
  ECardResult FormatCard(EMemoryCardPort port);
  bool IsMemoryCardInserted(EMemoryCardPort port);
  ECardResult GetSectorSize(EMemoryCardPort port, uint& sectorSizeOut);
  ECardResult GetNumFreeBytes(EMemoryCardPort port, uint& freeBytesOut);
  ECardResult GetFileStatus(EMemoryCardPort port, int fileNo, CCardFileStatus& statusOut);
  int GetFileNumber(const CCardFileInfo& info);
  ECardResult OpenFile(EMemoryCardPort port, const rstl::string& name, CCardFileInfo& info);
  ECardResult CreateFile(EMemoryCardPort port, const rstl::string& name, uint size,
                         CCardFileInfo& info);
  ECardResult CloseFile(CCardFileInfo& info);
  ECardResult Read(CCardFileInfo& info, void* dest, unsigned long len, unsigned long offset);
  ECardResult Write(CCardFileInfo& info, const void* src, unsigned long len, unsigned long offset);
#else
  static ECardResult GetResultCode(int);
#if RSTL_KYOTO_PROTO_STRIPPED_FUNCTIONS
  // Guessed name; stripped from the link.
  static void PrintResult(ECardResult result);
#endif
  static ECardResult MountCard(EMemoryCardPort port);
  static ECardResult MountCardSync(EMemoryCardPort port);
  static ECardResult CheckCard(EMemoryCardPort port);
  static ECardResult GetStatus(EMemoryCardPort port, int fileNo, CardStat& statOut);
  static ECardResult SetStatus(EMemoryCardPort port, int fileNo, const CardStat& stat);
  // Guessed name
  static ECardResult SetStatusSync(EMemoryCardPort port, int fileNo, const CardStat& stat);
  static ECardResult DeleteFile(EMemoryCardPort port, const rstl::string& name);
  static ECardResult FastDeleteFile(EMemoryCardPort port, int fileNo);
  static ECardResult FormatCard(EMemoryCardPort port);
  static ECardResult FormatCardSync(EMemoryCardPort port); // Guessed name

  static ProbeResults IsMemoryCardInserted(EMemoryCardPort);
  static ECardResult GetSerialNo(EMemoryCardPort port, long long& serialOut);
  static ECardResult UnmountCard(EMemoryCardPort);
  static ECardResult Rename(EMemoryCardPort, const rstl::string&, const rstl::string&);
  static ECardResult GetNumFreeBytes(EMemoryCardPort port, uint& freeBytes, uint& freeFiles);
  static TCardWorkArea& WorkAreaVector(EMemoryCardPort port);
  static char* AllocCardWorkArea(EMemoryCardPort port);
  static void FreeCardWorkArea(EMemoryCardPort port);
  inline void Initialize(IF_TARGET_PC(const char* game, const char* maker));

  static bool mIsCardBusy;
#endif

private:
  static bool mIsInitialized;
  static bool mIsCardSysExists;
  static TCardWorkArea mWorkAreaA;
  static TCardWorkArea mWorkAreaB;
};

#if RSTL_VERSION != RSTL_GM8EAB_00
NESTED_CHECK_SIZEOF(CMemoryCardSys, CCardFileInfo,
                    RSTL_CORRUPTION         ? 0x190
                    : RSTL_CARD_SAVE_BLOCKS ? 0x16c
                                            : 0x114)

#if !RSTL_CARD_SAVE_BLOCKS
inline CMemoryCardSys::CCardFileInfo::~CCardFileInfo() {}
#endif

#if RSTL_PRIME1
inline CMemoryStreamOut CMemoryCardSys::CCardFileInfo::BeginMemoryOut(uint sz) {
  mSaveBuffer.resize(sz);
  return CMemoryStreamOut(mSaveBuffer.data(), sz);
}
#endif
#endif // RSTL_VERSION != RSTL_GM8EAB_00

struct SMemoryCardFileInfo {
  CARDFileInfo mFileInfo;
  rstl::string mName;
  rstl::vector< uchar, rstl::aligned_allocator > mSaveFileData;
  rstl::vector< uchar > mSaveData;

  SMemoryCardFileInfo(int cardPort, const rstl::string& name);
  SMemoryCardFileInfo(const SMemoryCardFileInfo& other)
  : mFileInfo(other.mFileInfo)
  , mName(other.mName)
  , mSaveFileData(other.mSaveFileData)
  , mSaveData(other.mSaveData) {}
  ~SMemoryCardFileInfo() {}

  ECardResult Open();
  ECardResult Close();
  CMemoryCardSys::EMemoryCardPort GetFileCardPort();
  int GetFileNo() const;
  ECardResult StartRead();
  ECardResult TryFileRead();
  ECardResult FileRead();
  ECardResult GetSaveDataOffset(uint& offOut);
};
CHECK_SIZEOF(SMemoryCardFileInfo, 0x44);

extern CMemoryCardSys* gpMemoryCardSys;

#endif // _CMEMORYCARDSYS
