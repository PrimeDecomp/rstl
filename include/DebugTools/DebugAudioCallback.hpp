#ifndef _DEBUGTOOLS_DEBUGAUDIOCALLBACK
#define _DEBUGTOOLS_DEBUGAUDIOCALLBACK

#include "Kyoto/Audio/CAudioSys.hpp"

class CDebugAudioCallback {
public:
  CDebugAudioCallback() : mDisabled(false), mRestore(false) {}

  bool IsDisabled() const { return mDisabled; }

  void SetDisabled(bool disabled) {
    if (disabled == mDisabled)
      return;

    // Only restore a callback that this menu actually suspended.
    if (disabled) {
      mRestore = CAudioSys::IsAICallbackEnabled();
      if (mRestore)
        CAudioSys::EnableAICallback(false);
    } else if (mRestore) {
      CAudioSys::EnableAICallback(true);
    }
    mDisabled = disabled;
  }

private:
  bool mDisabled;
  bool mRestore;
};

#endif
