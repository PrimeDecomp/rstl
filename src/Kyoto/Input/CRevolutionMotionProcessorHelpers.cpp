#include "Kyoto/Input/CRevolutionMotionProcessor.hpp"

CVector3f CRevolutionMotionProcessor::ApplyAccelerationDeadzone(const CVector3f& acceleration,
                                                                const CVector3f& gravityUnits,
                                                                float deadzone) {
  CVector3f result = acceleration;
  const CVector3f limits(deadzone + gravityUnits.GetX(), deadzone + gravityUnits.GetY(),
                         deadzone + gravityUnits.GetZ());
  if (acceleration.GetX() > limits.GetX()) {
    result[kDX] -= limits.GetX();
  } else if (acceleration.GetX() < -limits.GetX()) {
    result[kDX] += limits.GetX();
  } else {
    result[kDX] = 0.f;
  }
  if (acceleration.GetY() > limits.GetY()) {
    result[kDY] -= limits.GetY();
  } else if (acceleration.GetY() < -limits.GetY()) {
    result[kDY] += limits.GetY();
  } else {
    result[kDY] = 0.f;
  }
  if (acceleration.GetZ() > limits.GetZ()) {
    result[kDZ] -= limits.GetZ();
  } else if (acceleration.GetZ() < -limits.GetZ()) {
    result[kDZ] += limits.GetZ();
  } else {
    result[kDZ] = 0.f;
  }
  return result;
}

CVector3f CRevolutionMotionProcessor::NormalizeAcceleration(const CVector3f& acceleration,
                                                            const CVector3f& gravityUnits) {
  return CVector3f(acceleration.GetX() / gravityUnits.GetX(),
                   acceleration.GetY() / gravityUnits.GetY(),
                   acceleration.GetZ() / gravityUnits.GetZ());
}
