#include "rstl/RstlVersions.h"
#include "Kyoto/Text/CImageInstruction.hpp"

#include "Kyoto/Math/CVector2i.hpp"
#include "Kyoto/Text/CFontRenderState.hpp"
#include "Kyoto/Text/CLineInstruction.hpp"
#include "Kyoto/Text/CTextRenderBuffer.hpp"

#if (!RSTL_PRIME1 && RSTL_VERSION >= RSTL_R32J) || RSTL_RETAIL_CORRUPTION
inline
#endif
int CFontImageDef::CalculateHeight() const {
  return GetHeight() - (GetHeight() - CalculateBaseline());
}

void CImageInstruction::Invoke(CFontRenderState& state, CTextRenderBuffer* buf) const {
  if (mImage.IsLoaded() && !mImage.GetImages().empty()) {
    if (state.GetBlock()->GetTextDirection() == kTD_Horizontal) {
      if (buf) {
#if RSTL_RETAIL_CORRUPTION
        const int x = state.GetX();
        const int y = state.GetY() + state.GetLine()->GetBaseline() - mImage.CalculateBaseline();
        if (mImageIndex == -1) {
          buf->AddImage(CVector2i(x, y), mImage);
        } else {
          buf->AddImage(CVector2i(x, y), mImageIndex);
        }
#elif RSTL_KYOTO_ECHOES_JAPAN
        // NTSC-J centres the image on the line.
        buf->AddImage(
            CVector2i(state.GetX(),
                      state.GetY() - (mImage.GetHeight() - state.GetLine()->GetHeight()) / 2),
            mImage);
#else
        buf->AddImage(CVector2i(state.GetX(), state.GetY() + state.GetLine()->GetBaseline() -
                                                  mImage.CalculateBaseline()),
                      mImage);
#endif
      }
      state.SetX(state.GetX() + mImage.GetWidth());
    } else {
      int offset = (state.GetLine()->GetWidth() - mImage.GetWidth()) / 2;
      if (buf) {
        buf->AddImage(CVector2i(offset + state.GetX(), state.GetY()), mImage);
      }
      state.SetY(state.GetY() + mImage.CalculateHeight());
    }
  }
}

void CImageInstruction::GetAssets(rstl::vector< CToken >& assetsOut) const {
  for (int i = 0; i < mImage.GetImages().size(); ++i) {
    assetsOut.push_back_unsafe(mImage.GetImages()[i]);
  }
}

