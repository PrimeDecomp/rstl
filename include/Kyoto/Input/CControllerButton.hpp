#ifndef _CCONTROLLERBUTTON
#define _CCONTROLLERBUTTON

#include "rstl/RstlVersions.h"
#include "rstl/types.h"

class CControllerButton {
public:
  CControllerButton();
#if RSTL_RETAIL_CORRUPTION
  void Reset(); // Guessed name
#endif

  // Guessed name
  void Update(const bool pressed) {
    mPressEvent = pressed & (pressed ^ mPressed);
    mReleaseEvent = mPressed & (pressed ^ mPressed);
    mPressed = pressed;
  }

  void SetIsPressed(const bool pressed) { mPressed = pressed; }
  const bool GetIsPressed() const { return mPressed; }
  void SetPressEvent(const bool press) { mPressEvent = press; }
  const bool GetPressEvent() const { return mPressEvent; }
  void SetReleaseEvent(const bool release) { mReleaseEvent = release; };
  const bool GetReleaseEvent() const { return mReleaseEvent; }

private:
  bool mPressed;
  bool mPressEvent;
  bool mReleaseEvent;
};

#if !RSTL_FINAL_INPUT_PAD_SNAPSHOT
inline CControllerButton::CControllerButton() : mPressed(false), mPressEvent(false), mReleaseEvent(false) {}
#endif

#endif // _CCONTROLLERBUTTON
