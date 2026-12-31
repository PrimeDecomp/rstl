#include "Kyoto/Text/CCharacterExtraSpaceInstruction.hpp"

#include "Kyoto/Text/CFontRenderState.hpp"

void CCharacterExtraSpaceInstruction::Invoke(CFontRenderState& state,
                                             CTextRenderBuffer* buffer) const {
  state.GetOptions().SetCharacterExtraSpace(mSpacing);
}

#if !RSTL_TRILOGY_CORRUPTION
void CCharacterExtraSpaceInstruction::PageInvoke(CFontRenderState& state,
                                                 CTextRenderBuffer* buffer) const {
  Invoke(state, buffer);
}
#endif
