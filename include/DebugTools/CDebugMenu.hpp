#ifndef _DEBUGTOOLS_CDEBUGMENU
#define _DEBUGTOOLS_CDEBUGMENU

#include "Kyoto/Graphics/CGraphics.hpp"
#include "Kyoto/Input/CFinalInput.hpp"
#include "Kyoto/Math/CMath.hpp"
#include "Kyoto/Text/CFont.hpp"
#include "rstl/pair.hpp"
#include "rstl/string.hpp"
#include <math.h>
#include <string.h>

struct SMenuOption {
  SMenuOption(const char* label, int id) : mLabel(label), mId(id) {}
  const char* mLabel;
  int mId;
};

class CDebugMenu {
public:
  CDebugMenu(const rstl::string& title, const SMenuOption* options, int count, float fontScale,
             float lineSpacing, int selection);
  void Update(float dt);
  rstl::pair< int, int > ProcessInput(const CFinalInput& input);
  template < class Renderer >
  void Draw(Renderer& renderer) const;
  static float NextValue(float value, float min, float max, float step, const CFinalInput& input) {
    if (min == 0.f && max == 1.f && step == 1.f)
      return value == 0.f ? 1.f : 0.f;
    const bool backward = input.PRALeft() || input.PDPLeft() || input.PLALeft();
    const float delta = step * (input.DX() ? 10.f : 1.f);
    value += backward ? -delta : delta;
    return value > max ? min : value < min ? max : value;
  }
  int GetSelection() const { return mSelection; }
  enum { kInvalid = -1, kBack = -2 };

private:
  static float GetPulse(float t);
  rstl::string mTitle;
  const SMenuOption* mOptions;
  int mCount;
  int mSelection;
  float mTime;
  float mLastRepeatTime;
  int mScrollDirection;
  bool mInputArmed;
  CFont mFont;
  float mLineSpacing;
};

inline CDebugMenu::CDebugMenu(const rstl::string& title, const SMenuOption* options, int count,
                              float fontScale, float lineSpacing, int selection)
: mTitle(title)
, mOptions(options)
, mCount(count)
, mSelection(count == 0 ? 0 : CMath::Clamp(0, selection, count - 1))
, mTime(0.f)
, mLastRepeatTime(-0.3f)
, mScrollDirection(0)
, mInputArmed(false)
, mFont(fontScale)
, mLineSpacing(lineSpacing) {}

inline void CDebugMenu::Update(float dt) {
  mTime += dt;
  if (mCount && mScrollDirection && mTime - mLastRepeatTime > 0.3f) {
    mLastRepeatTime = mTime;
    mSelection = (mSelection + mScrollDirection + mCount) % mCount;
  }
}

inline rstl::pair< int, int > CDebugMenu::ProcessInput(const CFinalInput& input) {
  const rstl::pair< int, int > none(kInvalid, kInvalid);
  if (input.ControllerNumber() != 0 || !mCount)
    return none;
  if (!mInputArmed) {
    if (input.PA() || input.PStart() || input.PB())
      return none;
    mInputArmed = true;
  }
  int direction = 0;
  if (input.DDPUp() || input.DLAUp())
    direction = -1;
  if (input.DDPDown() || input.DLADown())
    direction = 1;
  if (direction != mScrollDirection) {
    // Corruption takes the first step on the next update.
    mScrollDirection = direction;
    mLastRepeatTime = mTime - 0.3f;
  }
  if (input.PB())
    return rstl::pair< int, int >(kBack, mSelection);
  if (input.PA() || input.PRALeft() || input.PRARight() || input.PDPLeft() || input.PDPRight() ||
      input.PLALeft() || input.PLARight())
    return rstl::pair< int, int >(mOptions[mSelection].mId, mSelection);
  return none;
}

inline float CDebugMenu::GetPulse(float t) {
  return (1.f + static_cast< float >(sin(6.2831853f * fmod(t, 20.f) / 20.f))) * 0.25f;
}

template < class Renderer >
void CDebugMenu::Draw(Renderer& renderer) const {
  static const char rightArrow[] = "\x88";
  static const char leftArrow[] = "\x8D";
  const CGraphics::CProjectionState projection = CGraphics::GetProjectionState();
  const CTransform4f view = CGraphics::GetViewMatrix();
  const CTransform4f model = CGraphics::GetModelMatrix();
  renderer.SetDepthReadWrite(false, false);
  static CColor sSelectedColor = CColor::Green(); // Guessed name

  const int fontSize = mFont.GetFontSize();
  const CViewport& viewport = CGraphics::GetViewport();
  const int rowHeight = static_cast< int >(mLineSpacing * static_cast< float >(fontSize));
  const int halfRow = rowHeight / 2;
  const int totalHeight = rowHeight * (mCount + 2);
  const int width = viewport.mWidth;
  int y = viewport.mHeight / 2 + totalHeight / 2 - halfRow;

  int maxLength = 0;
  for (int i = 0; i < mCount; ++i) {
    const int length = strlen(mOptions[i].mLabel);
    if (length > maxLength) {
      maxLength = length;
    }
  }
  if (static_cast< int >(mTitle.size()) + 6 > maxLength) {
    maxLength = mTitle.size() + 6;
  }
  const int x = width / 2 - (maxLength * fontSize) / 2;

  CGraphics::SetOrtho(static_cast< float >(CGraphics::GetViewport().mLeft),
                      static_cast< float >(CGraphics::GetViewport().mLeft + viewport.mWidth),
                      static_cast< float >(CGraphics::GetViewport().mTop + viewport.mHeight),
                      static_cast< float >(CGraphics::GetViewport().mTop), -1.f, 1.f);
  CGraphics::SetViewPointMatrix(CTransform4f::Identity());
  renderer.SetModelMatrix(CTransform4f::Identity());
  renderer.SetBlendMode_AlphaBlended();

  // Four corners pulsing out of phase.
  const float t = CGraphics::GetSecondsMod900();
  const float bottomLeftPulse = GetPulse(t);
  const float bottomRightPulse = GetPulse(5.f + t);
  const float topRightPulse = GetPulse(10.f + t);
  const float topLeftPulse = GetPulse(15.f + t);

  renderer.BeginTriangleStrip(4);
  renderer.PrimColor(bottomLeftPulse, bottomLeftPulse, bottomLeftPulse, 0.75f);
  const int frameTop = y + rowHeight;
  const int frameLeft = x + fontSize;
  const float left = static_cast< float >(frameLeft) - static_cast< float >(fontSize * 3);
  const float bottom = static_cast< float >(frameTop) - static_cast< float >(totalHeight) -
                       static_cast< float >(halfRow);
  renderer.PrimVertex(CVector3f(left, 0.f, bottom));
  renderer.PrimColor(bottomRightPulse, bottomRightPulse, bottomRightPulse, 0.75f);
  const float right =
      static_cast< float >(frameLeft + 10) + static_cast< float >(fontSize * maxLength);
  renderer.PrimVertex(CVector3f(right, 0.f, bottom));
  renderer.PrimColor(topLeftPulse, topLeftPulse, topLeftPulse, 0.75f);
  renderer.PrimVertex(CVector3f(left, 0.f, static_cast< float >(halfRow + frameTop)));
  renderer.PrimColor(topRightPulse, topRightPulse, topRightPulse, 0.75f);
  renderer.PrimVertex(CVector3f(right, 0.f, static_cast< float >(halfRow + frameTop)));
  renderer.EndPrimitive();

  // Row -1 is the title, drawn three times with a growing offset and half a row of extra space.
  for (int i = -1; i < mCount; ++i) {
    if (i == -1) {
      rstl::string title = rstl::string_l(" - ") + mTitle + rstl::string_l(" - ");
      mFont.DrawString(title.data(), x, y, CColor::Black());
      mFont.DrawString(title.data(), x + 1, y + 1, CColor::Grey());
      mFont.DrawString(title.data(), x + 2, y + 2, CColor::White());
      y -= halfRow;
    } else if (i == mSelection) {
      mFont.DrawString(leftArrow, x - fontSize, y, sSelectedColor);
      mFont.DrawString(mOptions[i].mLabel, x + 1, y - 1, sSelectedColor);
      mFont.DrawString(rightArrow, x + fontSize * maxLength, y, sSelectedColor);
    } else {
      mFont.DrawString(mOptions[i].mLabel, x, y, CColor::White());
    }
    y -= rowHeight;
  }
  CGraphics::SetProjectionState(projection);
  CGraphics::SetViewPointMatrix(view);
  renderer.SetModelMatrix(model);
  renderer.SetDepthReadWrite(true, true);
}

#endif
