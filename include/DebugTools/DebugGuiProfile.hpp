#ifndef _DEBUGTOOLS_DEBUGGUIPROFILE
#define _DEBUGTOOLS_DEBUGGUIPROFILE

#include "Kyoto/Basics/CStopwatch.hpp"
#include "Kyoto/Text/CFont.hpp"

#include <stdio.h>

struct SDebugGuiTime {
  s64 mUpdate;
  s64 mDraw;
};

// The last entry holds the inclusive total. Nested scopes only contribute element times.
struct SDebugGuiProfile {
  SDebugGuiTime* mTimes;
  const char* const* mNames;
  int mCount;

  void Reset() {
    for (int i = 0; i < mCount; ++i)
      mTimes[i].mUpdate = mTimes[i].mDraw = 0;
  }

  static void DrawLine(const CFont& font, const char* text, int right, int& y) {
    y -= font.GetFontSize();
    font.DrawString(text, right - font.StringWidth(text), y, CColor::White());
  }

  void Draw(const CFont& font, int right, int& y, bool drawOnly = false) const {
    DrawLine(font, drawOnly ? "AutoMapper draw (us)" : "GUI profile: update, draw (us)", right, y);
    for (int i = 0; i < mCount; ++i) {
      char text[128];
      if (drawOnly)
        sprintf(text, "%s: %5d", mNames[i], static_cast< int >(mTimes[i].mDraw));
      else
        sprintf(text, "%s: %5d, %5d", mNames[i], static_cast< int >(mTimes[i].mUpdate),
                static_cast< int >(mTimes[i].mDraw));
      DrawLine(font, text, right, y);
    }
  }
};

class CDebugGuiTimer {
public:
  CDebugGuiTimer(SDebugGuiProfile* profile, bool draw, int element = -1, bool root = true)
  : mProfile(profile), mDraw(draw), mRoot(root), mElement(element), mStart(0), mPrevious(0) {
    if (mProfile)
      mStart = mPrevious = CStopwatch::GetGlobalMicros();
  }

  ~CDebugGuiTimer() {
    if (mProfile) {
      SetElement(-1);
      if (mRoot)
        Accumulate(mProfile->mCount - 1, mPrevious - mStart);
    }
  }

  void SetElement(int element) {
    if (mProfile) {
      const s64 now = CStopwatch::GetGlobalMicros();
      if (mElement >= 0 && mElement < mProfile->mCount - 1)
        Accumulate(mElement, now - mPrevious);
      mPrevious = now;
      mElement = element;
    }
  }

private:
  void Accumulate(int index, s64 elapsed) {
    SDebugGuiTime& item = mProfile->mTimes[index];
    (mDraw ? item.mDraw : item.mUpdate) += elapsed;
  }

  SDebugGuiProfile* mProfile;
  bool mDraw;
  bool mRoot;
  int mElement;
  s64 mStart;
  s64 mPrevious;
};

#endif
