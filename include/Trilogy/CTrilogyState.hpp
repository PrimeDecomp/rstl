#ifndef _CTRILOGYSTATE
#define _CTRILOGYSTATE

#include "Trilogy/CTrilogyOptions.hpp"
#include "rstl/bit_vector.hpp"
#include "rstl/pair.hpp"
#include "rstl/reserved_vector.hpp"
#include "rstl/static_assert.hpp"

class CInputStream;
class COutputStream;

// Names not marked as guessed come from the Trilogy selfiles. Storage layout is reconstructed;
// constructors and serialization retain their native implementations. Offset-only members have
// unresolved meanings.
class CTrilogyState {
public:
  // The enumerators are unknown; there are eight counters.
  enum EBonusCredit { kBC_Count = 8 };

  CTrilogyState();
  explicit CTrilogyState(CInputStream& in);
  void PutTo(COutputStream& out) const;         // Guessed name.
  bool IsGalleryItemSelectable(int item) const; // Guessed name.
  void AddBonusCredit(EBonusCredit credit, uint count);
  void RestorePurchases();                      // Guessed name.
  void SnapshotPurchases();                     // Guessed name.
  // Guessed names, from the inline option accessors in CGameOptions.
  const CTrilogyOptions& GetOptions() const { return mOptions; }
  CTrilogyOptions& Options() { return mOptions; }
  void SetReturningFromMultiplayer(bool returning) {
    mReturningFromMultiplayer = returning;
  } // Guessed name
  void SetSavingEnabled(bool enabled) { mSavingEnabled = enabled; }     // Guessed name
  void SetSaveIdx(uint idx) { mSaveIdx = idx; }                        // Guessed name
  uint GetSaveIdx() const { return mSaveIdx; }                          // Guessed name
  bool IsSavingEnabled() const { return mSavingEnabled; }               // Guessed name
  int GetEchoesDifficulty() const { return mEchoesRecord.mDifficulty; } // Guessed name
  void SetEchoesDifficulty(int difficulty) {
    mEchoesRecord.mDifficulty = difficulty;
  } // Guessed name
  void MarkEchoesCompleted() { // Guessed name
    mEchoesRecord.mCompleted = true;
    mEchoesRecord.mCompletedDifficulties[mEchoesRecord.mDifficulty] = true;
  }
  void SetGalleryItemSelectable(int item);
  void SetGalleryItemPurchased(
      int item); // Guessed name; sets the bit queried by IsGalleryItemPurchased.
  bool IsGalleryItemPurchased(int item) const;
  bool IsGalleryItemActive(int item) const;

  enum EBonusItem { kBI_ScreenshotTool = 8 }; // Guessed names, from the screenshot request.

  // Guessed type and enumerator names; the game records are ordered Prime, Echoes, Corruption.
  enum EGame { kG_Prime, kG_Echoes, kG_Corruption };

  // Guessed record and member names from the three game writers and the frontend slot display.
  struct SGameRecord {
    SGameRecord();
    explicit SGameRecord(CInputStream& in);
    void PutTo(COutputStream& out) const; // Guessed name.

    bool IsCompleted() const { return mCompleted; } // Guessed name
    void SetCompleted(bool completed) { mCompleted = completed; } // Guessed name

    int mDifficulty;
    uint mSuitIndex;
    uint x8_; // Prime writes a percentage. Echoes and Corruption write item counts.
    double mPlayTime;
    uint mEnergyTanks;
    rstl::reserved_vector< bool, 3 > mCompletedDifficulties;
    u64 mWorldId;
    bool mCompleted;
    bool mIsEchoesDarkWorld;
  };

  SGameRecord& EchoesRecord() { return mEchoesRecord; } // Guessed name
  const SGameRecord& GetGameRecord(EGame game) const { // Guessed name
    switch (game) {
    case kG_Prime:
      return mPrimeRecord;
    case kG_Echoes:
      return mEchoesRecord;
    default:
      return mCorruptionRecord;
    }
  }

private:
  CTrilogyOptions mOptions;
  bool mReturningFromMultiplayer; // Guessed name
  bool mSavingEnabled;
  uint mSaveIdx;
  uint x30_;
  rstl::pair< uint, u64 > x38_;
  // Guessed member names, based on the record initialization and gallery flag accessors.
  SGameRecord mPrimeRecord;
  SGameRecord mEchoesRecord;
  SGameRecord mCorruptionRecord;
  rstl::bit_vector<> mSelectableGalleryItems;
  rstl::bit_vector<> mPurchasedGalleryItems;
  rstl::bit_vector<> mPurchasedBonusItems;
  rstl::reserved_vector< uint, 8 > mCredits; // Guessed name
  rstl::bit_vector<> mSavedSelectableGalleryItems;
  rstl::bit_vector<> mSavedPurchasedGalleryItems;
  rstl::bit_vector<> mSavedPurchasedBonusItems;
  rstl::reserved_vector< uint, 8 > mSavedCredits; // Guessed name.
};
#if RSTL_WII_LAYOUT_CHECKS
CHECK_SIZEOF(CTrilogyState, 0x198)
#endif
NESTED_CHECK_SIZEOF(CTrilogyState, SGameRecord, 0x38)

extern CTrilogyState* gpTrilogyState;

#endif // _CTRILOGYSTATE
