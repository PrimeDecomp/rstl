#include "Trilogy/CTrilogyUtil.hpp"

#include "Kyoto/Basics/CBasics.hpp"
#include "Kyoto/CDvdFile.hpp"
#include "Kyoto/CSaveRegion.hpp"
#include "Kyoto/Graphics/CGraphics.hpp"
#include "Kyoto/Streams/CMemoryStreamOut.hpp"
#include "Trilogy/CTrilogySaveDriver.hpp"
#include "Trilogy/CTrilogyState.hpp"
#include "rstl/string.hpp"

#include "TrilogyGameHooks.hpp"

extern "C" void OSSetSaveRegion(void*, void*);
extern "C" void OSExecl(const char* dolFile, const char* arg0, ...);

namespace {
#if RSTL_TRILOGY_DISC
const char skPrimeDolName[] = "/rs5mp1_p.dol";
const char skEchoesDolName[] = "/rs5mp2_p.dol";
const char skCorruptionDolName[] = "/rs5mp3_p.dol";
#else
const char skPrimeDolName[] = "/rs5mp1jpn_p.dol";
const char skEchoesDolName[] = "/rs5mp2jpn_p.dol";
#endif
const char skFrontEndDolName[] = "/rs5fe_p.dol";

const char* const skPrimeDol = skPrimeDolName;
const char* const skEchoesDol = skEchoesDolName;
#if RSTL_TRILOGY_DISC
const char* const skCorruptionDol = skCorruptionDolName;
#endif
const char* const skFrontEndDol = skFrontEndDolName;
CTrilogyUtil::EGameType sGameType = static_cast< CTrilogyUtil::EGameType >(-1);
} // namespace

void CTrilogyUtil::LaunchFrontEnd() { LaunchGame(skFrontEndDol, true); }

void CTrilogyUtil::LaunchGame(const char* path, bool frontEnd) {
  enum { kPrepareBeforeTransfer = RSTL_TRILOGY_DISC };
  if (kPrepareBeforeTransfer) {
    PrepareForTrilogyLaunch();
  }
  CMemoryStreamOut stream(CSaveRegion::GetSaveBuffer(), CSaveRegion::kSaveBufferSize);
  stream.WriteBool(CGraphics::GetProgressiveMode());
  stream.WriteBool(frontEnd);
  gpTrilogyState->PutTo(stream);
  stream.Flush();

  if (kPrepareBeforeTransfer) {
    CGraphics::BlankScreen();
  }
  CBasics::CopyMemoryAndFlush(CSaveRegion::GetSaveRegionStart(), CSaveRegion::GetSaveBuffer(),
                              CSaveRegion::kSaveBufferSize);
  OSSetSaveRegion(CSaveRegion::GetSaveRegionStart(), CSaveRegion::GetSaveRegionEnd());
  if (!kPrepareBeforeTransfer) {
    CGraphics::BlankScreen();
  }
  OSExecl(path, nullptr);
}

CTrilogyUtil::EGameType CTrilogyUtil::GetGameType() {
  if (sGameType == static_cast< EGameType >(-1)) {
    rstl::string primePath("..");
    rstl::string echoesPath("..");
#if RSTL_TRILOGY_DISC
    rstl::string corruptionPath("..");
#endif
    primePath.append(skPrimeDol, -1);
    echoesPath.append(skEchoesDol, -1);
#if RSTL_TRILOGY_DISC
    corruptionPath.append(skCorruptionDol, -1);
#endif

    const bool hasPrime = CDvdFile::FileExists(primePath.data());
    const bool hasEchoes = CDvdFile::FileExists(echoesPath.data());
#if RSTL_TRILOGY_DISC
    const bool hasCorruption = CDvdFile::FileExists(corruptionPath.data());
#else
    const bool hasCorruption = true;
#endif
    if (hasPrime && hasEchoes && hasCorruption) {
      sGameType = kGT_Trilogy;
    } else {
      sGameType = hasPrime ? kGT_Prime1 : kGT_Prime2;
    }
  }
  return sGameType;
}

CTrilogySaveDriver::SStorageLayout::SStorageLayout() {
  const int blockSize = 16 * 1024;
  const int absentGameSize = 70;
  const int primeOrEchoesSize = 12020;
  const CTrilogyUtil::EGameType game = CTrilogyUtil::GetGameType();
  const bool hasPrime = game == CTrilogyUtil::kGT_Prime1 || game == CTrilogyUtil::kGT_Trilogy;
  const bool hasEchoes = game == CTrilogyUtil::kGT_Prime2 || game == CTrilogyUtil::kGT_Trilogy;
  const bool hasCorruption = RSTL_TRILOGY_DISC && game == CTrilogyUtil::kGT_Trilogy;

  mSystemSize = 1900;
  if (hasPrime) {
    mPrimeSize = primeOrEchoesSize;
  } else {
    mPrimeSize = absentGameSize;
  }
  if (hasEchoes) {
    mEchoesSize = primeOrEchoesSize;
  } else {
    mEchoesSize = absentGameSize;
  }
  if (hasCorruption) {
    mCorruptionSize = 73520;
  } else {
    mCorruptionSize = absentGameSize;
  }
  mJournalSize = 5000;

  mTotalSize = mSystemSize + mPrimeSize + mEchoesSize + mCorruptionSize + mJournalSize;
  mPrimeOffset = mSystemSize;
  mEchoesOffset = mPrimeOffset + mPrimeSize;
  mCorruptionOffset = mEchoesOffset + mEchoesSize;
  mJournalOffset = mCorruptionOffset + mCorruptionSize;
  mBlockCount = (static_cast< int >(mTotalSize) + blockSize - 1) / blockSize;
  mAlignedSize = mBlockCount * blockSize;
}
