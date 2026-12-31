#ifndef _CGAPINSTRUCTION
#define _CGAPINSTRUCTION

#include "Kyoto/Text/CInstruction.hpp"
#include "rstl/static_assert.hpp"

#if RSTL_RETAIL_CORRUPTION
class CGapInstruction : public CInstruction { // Guessed name
public:
  CGapInstruction(int width, int x) : mWidth(width), mX(x) {}

  void Invoke(CFontRenderState& state, CTextRenderBuffer* buf) const override;
  bool IsGapInstruction() const override { return true; }

  int GetWidth() const { return mWidth; }
  void SetWidth(int width) { mWidth = width; }
  int GetX() const { return mX; }

private:
  int mWidth;
  int mX;
};

CHECK_SIZEOF(CGapInstruction, 0xc)
#endif

#endif // _CGAPINSTRUCTION
