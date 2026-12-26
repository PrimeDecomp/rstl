#include "Trilogy/CTrilogyState.hpp"

#include "Kyoto/Streams/CInputStream.hpp"
#include "Kyoto/Streams/COutputStream.hpp"
#include "Trilogy/CTrilogyUtil.hpp"

namespace {
struct SBonusItem {
  int mId;
  const char* mName;
};

const char skFusionSuitName[] = "MP1 - Fusion Suit";
const char skBumperStickersName[] = "Ship Bumper Stickers";
const char skScreenshotToolName[] = "Screen Shot Tool";
const char skBobbleHeadName[] = "Mii Bobble Head";

const SBonusItem skBonusItems[] = {
    {64, skFusionSuitName},
    {7, skBumperStickersName},
    {8, skScreenshotToolName},
    {9, skBobbleHeadName},
};

uint skUnsetStateWord = ~0u;
u64 skUnsetStateWideWord = static_cast< u64 >(-1);

const int skGalleryItemCount = 88;
const int skBonusItemCount = sizeof(skBonusItems) / sizeof(skBonusItems[0]);
} // namespace

CTrilogyState* gpTrilogyState;

CTrilogyState::CTrilogyState()
: mOptions()
, mReturningFromMultiplayer(false)
, mSavingEnabled(true)
, mSaveIdx(0)
, x30_(0)
, x38_(skUnsetStateWord)
, x40_(skUnsetStateWideWord)
, mSelectableGalleryItems(skGalleryItemCount, true)
, mPurchasedGalleryItems(skGalleryItemCount, false)
, mPurchasedBonusItems(skBonusItemCount, false)
, mCredits(8, 0)
, mSavedSelectableGalleryItems(skGalleryItemCount, true)
, mSavedPurchasedGalleryItems(skGalleryItemCount, false)
, mSavedPurchasedBonusItems(skBonusItemCount, false)
, mSavedCredits(8, 0) {
  const int disabledGalleryItems[] = {
      1,  2,  3,  4,  5,  10, 11, 12, 13, 14, 15, 56, 59, 61, 62, 51, 58, 6,  52,
      53, 54, 55, 57, 60, 63, 64, 65, 66, 67, 68, 17, 18, 19, 20, 21, 22, 23, 24,
      25, 26, 27, 28, 29, 30, 31, 70, 71, 72, 73, 74, 33, 34, 35, 36, 37, 38, 39,
      40, 41, 42, 43, 44, 45, 46, 47, 48, 79, 80, 82, 83, 84, 85, 86, 87,
  };
  const int purchasedGalleryItems[] = {16, 32, 75, 76, 77, 78, 81};

  for (int i = 0; i < sizeof(disabledGalleryItems) / sizeof(disabledGalleryItems[0]); ++i) {
    mSelectableGalleryItems[disabledGalleryItems[i]] = false;
  }
  for (int i = 0; i < sizeof(purchasedGalleryItems) / sizeof(purchasedGalleryItems[0]); ++i) {
    mPurchasedGalleryItems[purchasedGalleryItems[i]] = true;
  }
  SnapshotPurchases();
}

CTrilogyState::CTrilogyState(CInputStream& in)
: mOptions(in)
, mReturningFromMultiplayer(in.ReadBool())
, mSavingEnabled(in.ReadBool())
, mSaveIdx(in.ReadUint32())
, x30_(in.ReadUint32())
, x38_(in.ReadUint32())
, x40_(in.ReadInt64())
, mPrimeRecord(in)
, mEchoesRecord(in)
, mCorruptionRecord(in)
, mSelectableGalleryItems(in)
, mPurchasedGalleryItems(in)
, mPurchasedBonusItems(in)
, mCredits(in) {
  SnapshotPurchases();
}

void CTrilogyState::PutTo(COutputStream& out) const {
  mOptions.PutTo(out);
  out.Put(mReturningFromMultiplayer);
  out.Put(mSavingEnabled);
  out.Put(mSaveIdx);
  out.Put(x30_);
  out.Put(x38_);
  out.Put(x40_);
  mPrimeRecord.PutTo(out);
  mEchoesRecord.PutTo(out);
  mCorruptionRecord.PutTo(out);
  mSelectableGalleryItems.PutTo(out);
  mPurchasedGalleryItems.PutTo(out);
  mPurchasedBonusItems.PutTo(out);
  mCredits.PutTo(out);
}

CTrilogyState::SGameRecord::SGameRecord()
: mDifficulty(1)
, x4_(-1)
, x8_(0)
, mPlayTime(0.0)
, x18_(0)
, mCompletedDifficulties(3, false)
, x28_(0)
, mCompleted(false)
, x31_(false) {}

CTrilogyState::SGameRecord::SGameRecord(CInputStream& in)
: mDifficulty(in.ReadInt32())
, x4_(in.ReadUint32())
, x8_(in.ReadUint32())
, mPlayTime(in.ReadDouble())
, x18_(in.ReadUint32())
, mCompletedDifficulties(in)
, x28_(in.ReadInt64())
, mCompleted(in.ReadBool())
, x31_(in.ReadBool()) {}

void CTrilogyState::SGameRecord::PutTo(COutputStream& out) const {
  out.Put(mDifficulty);
  out.Put(x4_);
  out.Put(x8_);
  out.Put(mPlayTime);
  out.Put(x18_);
  mCompletedDifficulties.PutTo(out);
  out.Put(x28_);
  out.Put(mCompleted);
  out.Put(x31_);
}

uint GetTrilogySaveSignature() {
  const bool includesCorruptionInSignature = RSTL_TRILOGY_DISC;
  uint signature = includesCorruptionInSignature ? 0x21 : 0x20;
  const CTrilogyUtil::EGameType game = CTrilogyUtil::GetGameType();
  const bool includesPrime = game == CTrilogyUtil::kGT_Prime1 || game == CTrilogyUtil::kGT_Trilogy;
  const bool includesEchoes = game == CTrilogyUtil::kGT_Prime2 || game == CTrilogyUtil::kGT_Trilogy;
  const bool includesCorruption =
      includesCorruptionInSignature && game == CTrilogyUtil::kGT_Trilogy;
  if (includesPrime) {
    signature ^= 'PRIM';
  }
  if (includesEchoes) {
    signature ^= 'ECHO';
  }
  if (includesCorruption) {
    signature ^= 'CORR';
  }
  return signature;
}

bool CTrilogyState::IsGalleryItemSelectable(int item) const {
  return mSelectableGalleryItems[item];
}

bool CTrilogyState::IsGalleryItemPurchased(int item) const { return mPurchasedGalleryItems[item]; }

// Guessed name.
static int GetBonusItemIndex(int item) {
  for (int i = 0; i < skBonusItemCount; ++i) {
    if (skBonusItems[i].mId == item) {
      return i;
    }
  }
  return -1;
}

bool CTrilogyState::IsGalleryItemActive(int item) const {
  return mPurchasedBonusItems[GetBonusItemIndex(item)];
}

void CTrilogyState::SetGalleryItemSelectable(int item) { mSelectableGalleryItems[item] = true; }

void CTrilogyState::SetGalleryItemPurchased(int item) { mPurchasedGalleryItems[item] = true; }

void CTrilogyState::AddBonusCredit(EBonusCredit credit, uint count) { mCredits[credit] += count; }

void CTrilogyState::SnapshotPurchases() {
  mSavedSelectableGalleryItems = mSelectableGalleryItems;
  mSavedPurchasedGalleryItems = mPurchasedGalleryItems;
  mSavedPurchasedBonusItems = mPurchasedBonusItems;
  mSavedCredits = mCredits;
}

void CTrilogyState::RestorePurchases() {
  mSelectableGalleryItems = mSavedSelectableGalleryItems;
  mPurchasedGalleryItems = mSavedPurchasedGalleryItems;
  mPurchasedBonusItems = mSavedPurchasedBonusItems;
  mCredits = mSavedCredits;
}
