#ifndef _DEBUGTOOLS_CDEBUGMENU
#define _DEBUGTOOLS_CDEBUGMENU

#include "DebugTools/DebugMenuDraw.hpp"
#include "Kyoto/Input/CFinalInput.hpp"
#include "Kyoto/Math/CMath.hpp"
#include "Kyoto/Text/CFont.hpp"
#include "rstl/pair.hpp"
#include "rstl/string.hpp"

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
  rstl::pair< int, int > ProcessInput(const CFinalInput& input, bool editValue = true);
#if RSTL_FINAL_INPUT_CONTROLLER_DATA
  static bool StartPressed(const CFinalInput& input) {
    return input.GetPressed(CFinalInput::kPC_Plus);
  }
  static bool AcceptPressed(const CFinalInput& input) {
    return input.GetPressed(CFinalInput::kPC_A);
  }
  static bool BackPressed(const CFinalInput& input) { return input.GetPressed(CFinalInput::kPC_B); }
  static bool LeftHeld(const CFinalInput& input) {
    return input.GetDigital(CFinalInput::kPC_DPadLeft);
  }
  static bool RightHeld(const CFinalInput& input) {
    return input.GetDigital(CFinalInput::kPC_DPadRight);
  }
  static bool OpenPressed(const CFinalInput& input) {
    return input.GetDigital(CFinalInput::kPC_NunchukZ) && StartPressed(input);
  }
#else
  static bool StartPressed(const CFinalInput& input) { return input.PStart(); }
  static bool AcceptPressed(const CFinalInput& input) { return input.PA(); }
  static bool BackPressed(const CFinalInput& input) { return input.PB(); }
  static bool LeftHeld(const CFinalInput& input) { return input.DDPLeft(); }
  static bool RightHeld(const CFinalInput& input) { return input.DDPRight(); }
  static bool OpenPressed(const CFinalInput& input) { return input.DZ() && StartPressed(input); }
#endif

  template < class Page >
  static Page GetMenuPage(Page current, Page first, Page second, const CFinalInput& input) {
    if (current == first && RightHeld(input))
      return second;
    if (current == second && LeftHeld(input))
      return first;
    return current;
  }
  template < class Renderer >
  void Draw(Renderer& renderer) const;
  static float NextValue(float value, float min, float max, float step, const CFinalInput& input) {
    SValue option(value, min, max, step);
    if (min == 0.f && max == 1.f && step == 1.f) {
      ToggleDebugMenuOption(option);
    } else {
      int steps = DecrementPressed(input) ? -1 : 1;
      if (FastAdjustHeld(input))
        steps *= 10;
      StepDebugMenuOption(option, steps);
    }
    return option.GetValue();
  }
  int GetSelection() const { return mSelection; }
  enum { kInvalid = -1, kBack = -2 };

private:
#if RSTL_FINAL_INPUT_CONTROLLER_DATA
  static bool FastAdjustHeld(const CFinalInput& input) {
    return input.GetDigital(CFinalInput::kPC_NunchukC);
  }
  static bool DecrementPressed(const CFinalInput& input) {
    return input.GetPressed(CFinalInput::kPC_DPadLeft) || input.GetPressed(CFinalInput::kPC_StickLeft);
  }
  static bool AdjustPressed(const CFinalInput& input) {
    return DecrementPressed(input) || input.GetPressed(CFinalInput::kPC_DPadRight) ||
           input.GetPressed(CFinalInput::kPC_StickRight);
  }
#else
  static bool FastAdjustHeld(const CFinalInput& input) { return input.DX(); }
  static bool DecrementPressed(const CFinalInput& input) {
    return input.PRALeft() || input.PDPLeft() || input.PLALeft();
  }
  static bool AdjustPressed(const CFinalInput& input) {
    return input.PRALeft() || input.PRARight() || input.PDPLeft() || input.PDPRight() ||
           input.PLALeft() || input.PLARight();
  }
#endif

  struct SValue {
    SValue(float value, float min, float max, float step)
    : mValue(value), mMin(min), mMax(max), mStep(step) {}

    float mValue;
    float mMin;
    float mMax;
    float mStep;

    float GetValue() const { return mValue; }
    float GetMin() const { return mMin; }
    float GetMax() const { return mMax; }
    float GetStep() const { return mStep; }
    void SetValue(float value) { mValue = value; }
  };

  rstl::string mTitle;
  const SMenuOption* mOptions;
  int mCount;
  int mSelection;
  float mTime;
  float mLastRepeatTime;
  EMenuScrollDirection mScrollDirection;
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
, mScrollDirection(kMenuScroll_None)
, mInputArmed(false)
, mFont(fontScale)
, mLineSpacing(lineSpacing) {}

inline void CDebugMenu::Update(float dt) {
  UpdateMenuSelection(dt, mTime, mLastRepeatTime, mScrollDirection, mSelection, mCount);
}

inline rstl::pair< int, int > CDebugMenu::ProcessInput(const CFinalInput& input, bool editValue) {
  const rstl::pair< int, int > none(kInvalid, kInvalid);
  if (input.ControllerNumber() != 0 || !mCount)
    return none;
  if (!mInputArmed) {
    if (AcceptPressed(input) || StartPressed(input) || BackPressed(input))
      return none;
    mInputArmed = true;
  }
#if RSTL_FINAL_INPUT_CONTROLLER_DATA
  const bool up = input.GetDigital(CFinalInput::kPC_DPadUp) || input.GetDigital(CFinalInput::kPC_StickUp);
  const bool down = input.GetDigital(CFinalInput::kPC_DPadDown) || input.GetDigital(CFinalInput::kPC_StickDown);
#else
  const bool up = input.DDPUp() || input.DLAUp();
  const bool down = input.DDPDown() || input.DLADown();
#endif
  if (up)
    ScrollMenu(kMenuScroll_Up, mScrollDirection, mTime, mLastRepeatTime);
  if (down)
    ScrollMenu(kMenuScroll_Down, mScrollDirection, mTime, mLastRepeatTime);
  if (!up && !down)
    mScrollDirection = kMenuScroll_None;
  if (BackPressed(input))
    return rstl::pair< int, int >(kBack, mSelection);
  if (AcceptPressed(input) || (editValue && AdjustPressed(input)))
    return rstl::pair< int, int >(mOptions[mSelection].mId, mSelection);
  return none;
}

template < class Renderer >
void CDebugMenu::Draw(Renderer& renderer) const {
  const CGraphics::CProjectionState projection = CGraphics::GetProjectionState();
  const CTransform4f view = CGraphics::GetViewMatrix();
  const CTransform4f model = CGraphics::GetModelMatrix();
  renderer.SetDepthReadWrite(false, false);
  static CColor sSelectedColor = CColor::Green(); // Guessed name

  const int fontSize = mFont.GetFontSize();
  const CViewport& viewport = CGraphics::GetViewport();
  int rowHeight;
  int halfRow;
  int totalHeight;
  const int width = viewport.mWidth;
  int y;
  GetDebugMenuRowLayout(fontSize, mLineSpacing, mCount, viewport, rowHeight, halfRow, totalHeight,
                        y);

  int maxLength = 0;
  for (int i = 0; i < mCount; ++i) {
    MeasureDebugMenuItem(mOptions[i], maxLength);
  }
  MeasureDebugMenuTitle(mTitle, maxLength);
  const int x = width / 2 - (maxLength * fontSize) / 2;

  BeginDebugMenu(&renderer, viewport);

  const float t = CGraphics::GetSecondsMod900();
  const float bottomLeftPulse = GetDebugMenuCornerPulse(t, kMenuCorner_BottomLeft);
  const float bottomRightPulse = GetDebugMenuCornerPulse(t, kMenuCorner_BottomRight);
  const float topRightPulse = GetDebugMenuCornerPulse(t, kMenuCorner_TopRight);
  const float topLeftPulse = GetDebugMenuCornerPulse(t, kMenuCorner_TopLeft);

  BeginDebugMenuFrame(&renderer, bottomLeftPulse);
  const int frameTop = y + rowHeight;
  const int frameLeft = x + fontSize;
  const float left = static_cast< float >(frameLeft) -
                     static_cast< float >(fontSize * kDebugMenuLeftPaddingGlyphs);
  const float bottom = GetDebugMenuBottom(frameTop, totalHeight, halfRow);
  renderer.PrimVertex(CVector3f(left, 0.f, bottom));
  SetDebugMenuCornerColor(&renderer, bottomRightPulse);
  const float right = static_cast< float >(frameLeft + kDebugMenuRightPaddingPixels) +
                      static_cast< float >(fontSize * maxLength);
  renderer.PrimVertex(CVector3f(right, 0.f, bottom));
  SetDebugMenuCornerColor(&renderer, topLeftPulse);
  renderer.PrimVertex(GetDebugMenuTopVertex(left, frameTop, halfRow));
  SetDebugMenuCornerColor(&renderer, topRightPulse);
  renderer.PrimVertex(GetDebugMenuTopVertex(right, frameTop, halfRow));
  renderer.EndPrimitive();

  // Row -1 is the title.
  for (int i = -1; i < mCount; ++i) {
    if (i == -1) {
      rstl::string title = rstl::string_l(" - ") + mTitle + rstl::string_l(" - ");
      DrawDebugMenuTitle(mFont, title, x, y, halfRow);
    } else if (i == mSelection) {
      DrawDebugMenuSelection(mFont, mOptions, i, x, y, fontSize, maxLength, sSelectedColor);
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
