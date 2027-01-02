#ifndef _CARAMTOKEN
#define _CARAMTOKEN

#include "rstl/types.h"

class CARAMToken {
#if !defined(TARGET_PC)
  static CARAMToken* sLists[7];
#endif

public:
  enum EStatus {
    kS_Zero,
    kS_One,
    kS_Two,
    kS_Three,
    kS_Four,
    kS_Five,
    kStatus_Unowned,
  };

  CARAMToken();
#if RSTL_PRIME1_DEMO
  CARAMToken(void* ptr, uint len);
#else
  CARAMToken(void* ptr, uint len, int unk);
#endif
  CARAMToken(const CARAMToken& other);
  ~CARAMToken();
#if RSTL_PRIME1_DEMO
  void PostConstruct(void* ptr, uint len);
  // Helps compile code with less version checks
  void PostConstruct(void* ptr, uint len, int) { PostConstruct(ptr, len); }
#else
  void PostConstruct(void* ptr, uint len, int unk);
#endif
  CARAMToken& operator=(const CARAMToken& other);
  const EStatus GetStatus() const { return mStatus; }
  int GetSize() const { return mDataLen; }
  bool LoadToMRAM();
  bool LoadToARAM();
  bool RefreshStatus();
  static void UpdateAllDMAs();

  void* ForceSyncMRAM();
  void ForceSyncARAM();

  void* GetMRAMSafe();

private:
  void InitiallyMoveToList();
  void MoveToList(EStatus status);
  void RemoveFromList();
  void MakeInvalid();

#if defined(TARGET_PC)
  mutable EStatus mStatus;
  mutable void* mMramPtr;
  mutable int mDataLen;
#else
  EStatus mStatus;
  void* mMramPtr;
  const void* mAramPtr;
  int mDataLen;
  uint mDmaHandle;
  CARAMToken* mPrev;
  CARAMToken* mNext;
#if !RSTL_PRIME1_DEMO
  bool x1c_24_ : 1;
#endif
#endif
};

#endif // _CARAMTOKEN
