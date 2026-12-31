#include "Kyoto/Text/CGapInstruction.hpp"

#include "Kyoto/Text/CFontRenderState.hpp"

#if RSTL_RETAIL_CORRUPTION
void CGapInstruction::Invoke(CFontRenderState& state, CTextRenderBuffer* buf) const {
  if (state.GetBlock()->GetTextDirection() == kTD_Horizontal) {
    state.SetX(mWidth + state.GetX());
  }
}
#endif
