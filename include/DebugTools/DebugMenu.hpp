#ifndef _DEBUGTOOLS_DEBUGMENU
#define _DEBUGTOOLS_DEBUGMENU

#include "Kyoto/Math/CAbsAngle.hpp"
#include <math.h>

template < class Option >
inline void StepDebugMenuOption(Option& option, int steps) {
  float value = option.GetValue() + steps * option.GetStep();
  if (value > option.GetMax()) {
    option.SetValue(option.GetMin());
  } else if (value < option.GetMin()) {
    option.SetValue(option.GetMax());
  } else {
    option.SetValue(value);
  }
}

template < class Option >
inline void ToggleDebugMenuOption(Option& option) {
  if (option.GetValue() == 0.f) {
    option.SetValue(1.f);
  } else {
    option.SetValue(0.f);
  }
}

enum EMenuScrollDirection { kMenuScroll_None, kMenuScroll_Up, kMenuScroll_Down };

inline void UpdateMenuSelection(float dt, float& time, float& lastRepeatTime,
                                const EMenuScrollDirection& direction, int& selection,
                                const int& count) {
  time += dt;
  if (time - lastRepeatTime > 0.3f) {
    lastRepeatTime = time;
    switch (direction) {
    case kMenuScroll_Up:
      if (selection == 0) {
        selection = count - 1;
      } else {
        selection = selection - 1;
      }
      break;
    case kMenuScroll_Down:
      if (selection == count - 1) {
        selection = 0;
      } else {
        selection = selection + 1;
      }
      break;
    default:
      break;
    }
  }
}

inline void ScrollMenu(EMenuScrollDirection next, EMenuScrollDirection& direction,
                       const float& time, float& lastRepeatTime) {
  if (direction != next) {
    direction = next;
    lastRepeatTime = time - 0.3f;
  }
}

// Adjacent corners are a quarter of the 20-second cycle apart.
enum EDebugMenuCorner {
  kMenuCorner_BottomLeft,
  kMenuCorner_BottomRight,
  kMenuCorner_TopRight,
  kMenuCorner_TopLeft
};

static inline float GetDebugMenuCornerPulse(float time, EDebugMenuCorner corner) {
  const float t =
      corner == kMenuCorner_BottomLeft ? time : 5.f * static_cast< float >(corner) + time;
  const float wrappedTime = static_cast< float >(fmod(t, 20.0));
  const CAbsAngle angle = CAbsAngle::FromDegrees(360.f * (wrappedTime / 20.f));
  return (1.f + static_cast< float >(sin(angle.AsRadians()))) / 4.f;
}

#endif
