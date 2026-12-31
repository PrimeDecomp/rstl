#include "Kyoto/Graphics/CGraphics.hpp"

namespace NGraphics {

CAlphaBufferStateResetter::CAlphaBufferStateResetter(EAlphaBufferType context)
: mState(CGraphics::GetAlphaContextState(context)), mContext(context) {}

CAlphaBufferStateResetter::~CAlphaBufferStateResetter() {
  CGraphics::RestoreAlphaContextState(mContext, mState);
}

CCompleteAlphaBufferStateResetter::CCompleteAlphaBufferStateResetter()
: mPreviousContext(static_cast< EAlphaBufferType >(CGraphics::GetAlphaContext())) {
  for (int i = 0; i < kABT_Count; ++i) {
    mStates.push_back(CGraphics::GetAlphaContextState(i));
  }
}

CCompleteAlphaBufferStateResetter::~CCompleteAlphaBufferStateResetter() {
  for (int i = 0; i < kABT_Count; ++i) {
    CGraphics::RestoreAlphaContextState(i, mStates[i]);
  }
  const EAlphaBufferType& previousContext = mPreviousContext;
  if (mPreviousContext != CGraphics::GetAlphaContext()) {
    CGraphics::AlphaSetCurrentAlphaBufferType(previousContext);
  }
}

} // namespace NGraphics
