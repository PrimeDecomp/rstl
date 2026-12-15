#ifndef _DEBUGTOOLS_CDEBUGMENU
#define _DEBUGTOOLS_CDEBUGMENU

namespace DebugTools {

// Each page and category owns its cursor. Opening it preserves the selection.
class CDebugMenu {
public:
  enum EAction { kNone, kSelect, kBack, kClose };

  CDebugMenu() : mSelection(0), mTime(0.f), mLastRepeatTime(-0.3f), mDirection(0), mArmed(false) {}

  void Open() {
    mDirection = 0;
    mArmed = false;
    mTime = 0.f;
    mLastRepeatTime = -0.3f;
  }

  int GetSelection() const { return mSelection; }

  EAction ProcessInput(bool up, bool down, bool select, bool back, bool start) {
    if (start)
      return kClose;
    if (!mArmed) {
      if (select || back)
        return kNone;
      mArmed = true;
    }
    const int direction = down ? 1 : up ? -1 : 0;
    if (mDirection != direction) {
      mDirection = direction;
      mLastRepeatTime = mTime - 0.3f;
    }
    return back ? kBack : select ? kSelect : kNone;
  }

  void Update(float dt, int count) {
    mTime += dt;
    if (count <= 0 || mSelection >= count)
      mSelection = 0;
    if (count > 0 && mDirection && mTime - mLastRepeatTime > 0.3f) {
      mLastRepeatTime = mTime;
      mSelection = (mSelection + mDirection + count) % count;
    }
  }

  static int ChangeValue(int value, int maximum, int step) {
    if (maximum == 1)
      return value == 0 ? 1 : 0;
    value += step;
    return value < 0 ? maximum : value > maximum ? 0 : value;
  }

private:
  int mSelection;
  float mTime;
  float mLastRepeatTime;
  int mDirection;
  bool mArmed;
};

} // namespace DebugTools
#endif
