#include "MetroidPrime/CHomeButtonMenu.hpp"

#include "Kyoto/CDvdRequest.hpp"
#include "Kyoto/Graphics/CTexture.hpp"

CHomeButtonMenu::SInterface::SInterface()
: mSize(nullptr)
, mInit(nullptr)
, mOpen(nullptr)
, mDraw(nullptr)
, mClose(nullptr)
, mShutdown(nullptr)
, mUpdate(nullptr)
, mStartBlackOut(nullptr) {}

CHomeButtonMenu::SBackdrop::SBackdrop() : mTexture(), mAlpha(0.f), mPhase(kP_FadeIn), mTime(0.f) {}

uint CHomeButtonMenu::GetTotalFileSize() const {
  uint total = 0;
  for (int i = 0; i < mFileSizes.size(); ++i) {
    total += mFileSizes[i];
  }
  return total;
}

void* CHomeButtonMenu::GetFileAddress(int index) const {
  uint offset = 0;
  for (int i = 0; i < index; ++i) {
    offset += mFileSizes[i];
  }
  return gpHomeButtonMenuMemory + offset;
}

void CHomeButtonMenu::RemoveBlock() { --mBlockCount; }
