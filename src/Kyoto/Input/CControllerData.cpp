#include "Kyoto/Input/CControllerData.hpp"

#if RSTL_RETAIL_CORRUPTION
void CControllerButton::Reset() {
  mPressed = false;
  mPressEvent = false;
  mReleaseEvent = false;
}

void CControllerAxis::Reset() {
  mRelative = mAbsolute = 0.f;
}
#endif

CControllerData::CControllerData()
: mConnected(false)
, mForceInputEvent(false)
, mMotorState(kMS_Stop)
, mPointerState(kPS_Tracking)
, mPointerValidFrameCount(0)
, mPointerInvalidFrameCount(0)
, mPointerPosition(CVector2f::Zero())
, mPointerDistance(0.f)
, mMotionMask(0)
, mSwingMask(0)
, mAxes(16)
, mContinuousAngleAxes(4)
, mReservedAxes(2)
, mButtons(64)
, mMotionButtons(16)
, mSwingButtons(12)
, mWiimoteSwingMask(0)
, mNunchukSwingMask(0) {}

#if RSTL_RETAIL_CORRUPTION
void CControllerData::ResetPointer() {
  mPointerPosition = CVector2f::Zero();
  mPointerDistance = 0.f;
  mPointerState = kPS_RecentlyLost;
  mPointerInvalidFrameCount = 0;
  mPointerValidFrameCount = 0;
  SetAxis(6, CControllerAxis());
  SetAxis(7, CControllerAxis());
}

void CControllerData::ResetButtons() {
  for (int i = 0; i < 64; ++i) {
    mButtons[i].Reset();
  }
  for (int i = 0; i < 16; ++i) {
    mMotionButtons[i].Reset();
  }
  for (int i = 0; i < 12; ++i) {
    mSwingButtons[i].Reset();
  }
}

void CControllerData::ResetAxes() {
  for (int i = 0; i < 16; ++i) {
    mAxes[i].Reset();
  }
  for (int i = 0; i < 4; ++i) {
    mContinuousAngleAxes[i].Reset();
  }
  for (int i = 0; i < 2; ++i) {
    mReservedAxes[i].Reset();
  }
}
#endif

void CControllerData::SetSwingMask(int device, uint mask) {
  switch (device) {
  case 0:
    mWiimoteSwingMask = mask;
    break;
  case 1:
    mNunchukSwingMask = mask;
    break;
  }
}

