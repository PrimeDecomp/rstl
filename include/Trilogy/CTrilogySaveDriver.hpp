#ifndef _CTRILOGYSAVEDRIVER
#define _CTRILOGYSAVEDRIVER

#include "Trilogy/CTrilogyState.hpp"
#include "rstl/auto_ptr.hpp"
#include "rstl/reserved_vector.hpp"
#include "rstl/single_ptr.hpp"
#include "rstl/static_assert.hpp"
#include "rstl/vector.hpp"

class CInputStream;
class COutputStream;

class CNandFile;
class CNandFileRequest;

// Guessed class and interface names for the NAND save driver.
class CTrilogySaveDriver {
public:
  enum EState {
    kS_Initial = 0,
    kS_Ready = 1,
    kS_DriverClosed = 2,
    kS_FileDeleteFailed = 4,
    kS_FileBad = 5,
    kS_FileCreateFailed = 6,
    kS_FileWriteFailed = 8,
    kS_FileDeleteBad = 9,
    kS_FileRead = 10,
    kS_FileCreate = 11,
    kS_FileWrite = 12,
    kS_FileWritePending = 13
  };
  typedef EState TState;
  enum EError { kE_OK = 0, kE_Error1 = 1, kE_Error2 = 2, kE_FileMissing = 3, kE_FileCorrupted = 4 };

  explicit CTrilogySaveDriver(bool importPersistent);
  ~CTrilogySaveDriver();
  static bool IsCardBusy(EState state);
  static bool IsCardReading(EState state);
  EState GetState() const { return mState; }
  EError GetError() const { return mError; }
  void Update(float dt);
  void StartCardProbe();
  bool StartFileRead(int slot);
  void StartFileCreate();
  void StartFileWrite();
  void StartFileDeleteBad();
  void BuildExistingFileSlot(int slot);

private:
  void HandleNandError(int result, EState failedState);                     // Guessed name
  void CompleteFileRead(int result);                                        // Guessed name
  void CompleteFileCreate(int result);                                      // Guessed name
  void CompleteFileDelete(int result);                                      // Guessed name
  void CompleteFileWrite(int result, EState nextState, EState failedState); // Guessed name
  void FinishSave();                                                        // Guessed name
  void SavePersistentOptions();                                             // Guessed name
  void LoadPersistentOptions();                                             // Guessed name
  void UpdateGameRecord();                                                 // Guessed name
  void BuildSystemData();                                                   // Guessed name
  void LoadSystemData();                                                    // Guessed name
  void BuildSaveFile();                                                     // Guessed name
  bool ReadSaveFile();                                                      // Guessed name
  bool LoadFileSlot(int slot);                                              // Guessed name
  void StartFileReadRequest();                                              // Guessed name
  void LoadSaveFile();                                                      // Guessed name
  bool IsSaveFileInvalid(const void* data) const;                           // Guessed name

  // Flag 0 marks an occupied slot. Flags 2 and 5 gate Echoes options and game data.
  struct SSlotFlags {
    SSlotFlags();
    explicit SSlotFlags(CInputStream& in);
    void PutTo(COutputStream& out) const; // Guessed name

    bool x0_, x1_, x2_, x3_, x4_, x5_, x6_;
  };
  // Guessed record/member names, from the constructor's partition calculations.
  struct SStorageLayout {
    SStorageLayout();

    uint mSystemSize;
    uint mPrimeSize;
    uint mEchoesSize;
    uint mCorruptionSize;
    uint mJournalSize;
    uint mTotalSize;
    uint mPrimeOffset;
    uint mEchoesOffset;
    uint mCorruptionOffset;
    uint mJournalOffset;
    uint mBlockCount;
    uint mAlignedSize;
  };

  typedef rstl::reserved_vector< uchar, 2000 > TSaveBuffer;

public:
  // Guessed name. The count belongs to the in-memory vector, not the file.
  struct SGameFileSlot {
    SGameFileSlot();
    explicit SGameFileSlot(CInputStream& in);
    void PutTo(COutputStream& out) const;
    void InitializeFromGameState();
    void LoadGameState() const;

    TSaveBuffer mSaveBuffer;
  };

private:
  EState mState;
  EError mError;
  rstl::reserved_vector< TSaveBuffer, 3 > mSaveBuffers;
  rstl::reserved_vector< SSlotFlags, 3 > mSlotFlags;
  rstl::reserved_vector< rstl::auto_ptr< SGameFileSlot >, 3 > mSavedBuffers;
  rstl::reserved_vector< rstl::auto_ptr< CTrilogyState >, 3 > mTrilogyStates;
  rstl::vector< uchar, rstl::aligned_allocator > mWorkingBuffer;
  rstl::single_ptr< CNandFile > mFile;
  rstl::single_ptr< CNandFileRequest > mRequest;
  SStorageLayout mStorageLayout;
  bool mInitialized;
  bool mImportPersistent;
  bool mUseMinimumWriteTime;
  float mWriteTime;
  bool x1828_; // Enables the minimum write delay in the Japanese release.
  bool x1829_; // Independently initialized by the Japanese driver; meaning unresolved.
};
#if RSTL_WII_LAYOUT_CHECKS
CHECK_SIZEOF(CTrilogySaveDriver, 0x182c)
NESTED_CHECK_SIZEOF(CTrilogySaveDriver, SGameFileSlot, 0x7d4)
#endif

#endif // _CTRILOGYSAVEDRIVER
