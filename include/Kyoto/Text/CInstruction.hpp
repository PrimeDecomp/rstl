#ifndef _CINSTRUCTION
#define _CINSTRUCTION
#include "rstl/RstlVersions.h"

#include "rstl/types.h"

#include "Kyoto/CToken.hpp"

#include "rstl/vector.hpp"

class CFontRenderState;
class CTextRenderBuffer;

class CInstruction {
public:
  virtual ~CInstruction() = 0;
  virtual void Invoke(CFontRenderState& state, CTextRenderBuffer* buf) const = 0;
#if RSTL_PRIME1_DEMO
  // Added after the Prime demo; its own form of the callers is not known yet.
  void PageInvoke(CFontRenderState& state, CTextRenderBuffer* buf) const;
#else
  virtual void PageInvoke(CFontRenderState& state, CTextRenderBuffer* buf) const {}
#endif
  virtual void GetAssets(rstl::vector< CToken >& assetsOut) const {}
  virtual uint GetAssetCount() const { return 0; }
#if RSTL_TRILOGY_CORRUPTION
  virtual bool IsBlockInstruction() const { return false; } // Guessed name
#endif
#if RSTL_VERSION >= RSTL_GM8P_00
  virtual bool IsLineInstruction() const { return false; }
#endif
#if RSTL_RETAIL_CORRUPTION
  virtual bool IsGapInstruction() const { return false; } // Guessed name
#endif
};

inline CInstruction::~CInstruction() {}

#endif // _CINSTRUCTION
