#ifndef _CHOMEBUTTONMENU
#define _CHOMEBUTTONMENU

#include "rstl/auto_ptr.hpp"
#include "rstl/reserved_vector.hpp"
#include "rstl/single_ptr.hpp"
#include "rstl/static_assert.hpp"

class CDvdRequest;
class CTexture;

// Guessed class, method and member names for the Wii HOME-menu service.
class CHomeButtonMenu {
public:
  CHomeButtonMenu();
  ~CHomeButtonMenu();
  void BeginLoad();
  void Update(float dt);
  uint GetTotalFileSize() const;
  void* GetFileAddress(int index) const;
  bool TryUnload();
  void Shutdown();
  bool CaptureMemory(void*& memory, uint& size);
  void ReleaseMemory();
  void SetBlackout(bool enabled);
  void AddBlock() { ++mBlockCount; }
  void RemoveBlock();
  void SetControllerError(bool active);                // Guessed name.
  bool GetIsMenuActive() const { return mMenuActive; } // Guessed name.
  bool GetIsLoaded() const { return mState == kS_Loaded; } // Guessed name.
  bool GetIsBlackout() const { return mBlackout; }         // Guessed name.

private:
  friend class CHomeButtonMenuFirstPass;
  friend class CHomeButtonMenuLastPass;

  enum EState { kS_Unloaded, kS_Loading, kS_Loaded };
  struct SInterface {
    SInterface();
    // Actual RSO export addresses; callable prototypes remain to be recovered.
    void* mSize;
    void* mInit;
    void* mOpen;
    void* mDraw;
    void* mClose;
    void* mShutdown;
    void* mUpdate;
    void* mStartBlackOut;
  };
  struct SBackdrop {
    enum EPhase { kP_FadeIn, kP_Hold, kP_FadeOut };
    SBackdrop();
    rstl::auto_ptr< CTexture > mTexture;
    float mAlpha;
    EPhase mPhase;
    float mTime;
  };

  void UpdateBackdrop();
  void UpdateLoad();

  bool CanOpen() const {
    bool canOpen = false;
    if (mState == kS_Loaded) {
      bool unblocked = mBlockCount == 0;
#if RSTL_HOME_MENU_CONTROLLER_ERROR
      unblocked = unblocked || mControllerError;
#endif
      if (unblocked) {
        canOpen = true;
      }
    }
    return canOpen;
  }

  EState mState;
  int mBlockCount;
#if RSTL_HOME_MENU_CONTROLLER_ERROR
  bool mControllerError : 1; // Guessed name.
#endif
  bool mUseBackdropWhenBlocked : 1;
  bool mMenuActive : 1;
  bool mBlackout : 1;
  bool mMemoryCaptured : 1;
  rstl::reserved_vector< rstl::single_ptr< CDvdRequest >, 4 > mRequests;
  rstl::reserved_vector< uint, 4 > mFileSizes;
  SInterface mInterface;
  rstl::single_ptr< CDvdRequest > mBackdropRequest;
  rstl::single_ptr< uchar > mBackdropData;
  SBackdrop mBackdrop;
};
CHECK_SIZEOF(CHomeButtonMenu, 0x70)

extern CHomeButtonMenu* gpHomeButtonMenu; // Guessed name.
extern uchar* gpHomeButtonMenuMemory;     // Guessed name; captured loading/menu workspace.

#if RSTL_HOME_MENU_CONTROLLER_ERROR
inline void CHomeButtonMenu::SetControllerError(bool active) { mControllerError = active; }
#endif

#endif // _CHOMEBUTTONMENU
