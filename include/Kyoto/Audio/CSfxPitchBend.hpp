#ifndef _CSFXPITCHBEND
#define _CSFXPITCHBEND

#include "rstl/static_assert.hpp"
#include "Kyoto/Audio/CSfxHandle.hpp"

// Guessed name: a timed pitch transition owned by CSfxManager.
class CSfxPitchBend {
public:
  CSfxPitchBend(const CSfxHandle& handle, ushort start, ushort target, float duration);
  // Guessed method names, supported by the manager's update/apply/retire sequence.
  void Update(float dt);
  bool IsFinished() const;
  const CSfxHandle& GetHandle() const { return mHandle; }
  ushort GetPitch() const { return mPitch; }
  ushort GetTargetPitch() const { return mTargetPitch; }

private:
  CSfxHandle mHandle;
  ushort mPitch;
  ushort mTargetPitch;
  float mTimeRemaining;
};
CHECK_SIZEOF(CSfxPitchBend, 0xc)

#endif // _CSFXPITCHBEND
