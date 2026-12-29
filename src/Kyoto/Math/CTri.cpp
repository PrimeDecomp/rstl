#include "Kyoto/Math/CTri.hpp"

#include "Kyoto/Math/CQuad.hpp"

#if !RSTL_KYOTO_TRI_CTOR_IN_HEADER
// Only CodeWarrior emits an inline function that this file does not call.
#if defined(__MWERKS__) && !RSTL_KYOTO_OUT_OF_LINE_GEOMETRY_CTORS
inline
#endif
CTri::CTri(const CVector3f& a, const CVector3f& b, const CVector3f& c)
: mPlane(a, b, c), mA(a), mB(b), mC(c) {}
#endif

CTri CQuad::GetTri(int index) const {
  switch (index) {
  default:
    return CTri(mA, mB, mC);
  case 0:
  case 4:
    return CTri(mA, mB, mC);
  case 1:
  case 5:
    return CTri(mB, mC, mD);
  case 2:
    return CTri(mC, mD, mA);
  case 3:
    return CTri(mD, mA, mB);
  }
}


#if !defined(__MWERKS__) && defined(__PPC__)
#include <dolphin/os.h>

#include <math.h>

// Functions clang references that CodeWarrior's libraries do not provide.
extern "C" void __cxa_pure_virtual() { OSPanic(__FILE__, __LINE__, "Pure virtual call"); }
float sqrt(float x) { return sqrtf(x); }

// 64-bit division goes by other names in CodeWarrior's runtime.
extern "C" {
long long __div2i(long long, long long);
long long __mod2i(long long, long long);
unsigned long long __div2u(unsigned long long, unsigned long long);
unsigned long long __mod2u(unsigned long long, unsigned long long);
long long __divdi3(long long a, long long b) { return __div2i(a, b); }
long long __moddi3(long long a, long long b) { return __mod2i(a, b); }
unsigned long long __udivdi3(unsigned long long a, unsigned long long b) { return __div2u(a, b); }
unsigned long long __umoddi3(unsigned long long a, unsigned long long b) { return __mod2u(a, b); }
}

// Only referenced by code that CodeWarrior's linker strips from its own objects.
#include <dolphin/card.h>
void rs_fatal_printf(const char* format, ...) { OSPanic(__FILE__, __LINE__, format); }
extern "C" s32 CARDRenameAsync(s32, const char*, const char*, CARDCallback) {
  return CARD_RESULT_FATAL_ERROR;
}
#endif
