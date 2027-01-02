#include "Kyoto/Alloc/CCallStack.hpp"

#if !RSTL_KYOTO_DEBUG_BUILD
extern "C" const char gkUnknownType[] = "UnknownType";
#endif

CCallStack::CCallStack(uint lineNum, const char* fileAndLine, const char* type)
: mLine(fileAndLine), mType(type) {}

#if RSTL_KYOTO_CALLSTACK_SIGNED_CTOR
CCallStack::CCallStack(int depth, const char* fileAndLine, const char* type)
: mLine(fileAndLine), mType(type) {}
#endif

const char* CCallStack::GetFileAndLineText() const { return mLine; }

const char* CCallStack::GetTypeText() const { return mType; }

#if RSTL_KYOTO_ASSERT_POPUP
// Names, arguments and sizes are from the map of Prime's debug build. The sizes leave room for
// nothing but a fixed result or an empty body.
bool CCallStack::LoadSymbols(const char*) { return false; }

void CCallStack::GetSymbolText(char*, int, uint) {}

void CCallStack::GetFileAndLine(char*, int&, uint) {}

uint CCallStack::GetNumFrames() const { return 0; }

const CCallStack::CFrame& CCallStack::GetFrame(uint) const {
  static const CFrame kFrame(0, 0, 0);
  return kFrame;
}
#endif
