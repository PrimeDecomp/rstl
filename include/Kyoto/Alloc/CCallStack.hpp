#ifndef _CCALLSTACK
#define _CCALLSTACK

#include "rstl/types.h"
#include "rstl/RstlVersions.h"

extern "C" const char gkUnknownType[];

class CCallStack {
public:
  CCallStack(uint lineNum, const char* lineStr, const char* type = gkUnknownType);
#if RSTL_KYOTO_CALLSTACK_SIGNED_CTOR
  // Prototype assertions retain the signed-depth constructor ABI.
  CCallStack(int depth, const char* source, const char* type);
#endif

  const char* GetFileAndLineText() const;
  const char* GetTypeText() const;

private:
  const char* mLine;
  const char* mType;
};

#if NONMATCHING
#define RS_SOURCE_LINE(line) __LINE__
#else
#define RS_SOURCE_LINE(line) line
#endif

// The "File.cpp(line) : " text that debug builds record for asserts and allocations.
#define RS_STRINGIZE_IMPL(x) #x
#define RS_STRINGIZE(x) RS_STRINGIZE_IMPL(x)
#define RS_SOURCE_POSITION(file, line) __FILE__ "(" RS_STRINGIZE(RS_SOURCE_LINE(line)) ") : "

#endif // _CCALLSTACK
