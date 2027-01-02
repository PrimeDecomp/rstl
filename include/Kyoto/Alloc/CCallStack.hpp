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

#if RSTL_KYOTO_ASSERT_POPUP
  // One stack frame. The console builds record none.
  class CFrame {
  public:
    CFrame(uint instrPtr, uint framePtr, uint stackPtr) // Guessed order
    : mInstrPtr(instrPtr), mFramePtr(framePtr), mStackPtr(stackPtr) {}

    uint GetInstrPtr() const { return mInstrPtr; }
    uint GetFramePtr() const { return mFramePtr; }
    uint GetStackPtr() const { return mStackPtr; }

  private:
    uint mInstrPtr;
    uint mFramePtr;
    uint mStackPtr;
  };

  // Symbol lookup, which does nothing on the console.
  static bool LoadSymbols(const char* fileName);
  static void GetSymbolText(char* buffer, int size, uint address);
  static void GetFileAndLine(char* buffer, int& line, uint address);

  uint GetNumFrames() const;
  const CFrame& GetFrame(uint index) const;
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
#if NONMATCHING
#define RS_SOURCE_POSITION(file, line) __FILE__ "(" RS_STRINGIZE(__LINE__) ") : "
#else
#define RS_SOURCE_POSITION(file, line) file "(" RS_STRINGIZE(line) ") : "
#endif

#endif // _CCALLSTACK
