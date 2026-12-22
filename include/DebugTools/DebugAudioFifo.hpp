#ifndef _DEBUGTOOLS_DEBUGAUDIOFIFO
#define _DEBUGTOOLS_DEBUGAUDIOFIFO

#include "Kyoto/Audio/CAIInterruptManager.hpp"
#include "Kyoto/Audio/CAudioSys.hpp"
#include "Kyoto/Graphics/CGX.hpp"
#include "Kyoto/Graphics/CGraphics.hpp"
#include "Kyoto/Graphics/CTexture.hpp"
#include "Kyoto/Math/CMath.hpp"
#include "rstl/macros.hpp"

#include <dolphin/ai.h>
#include <dolphin/os.h>
#include <string.h>

class CDebugAudioFifo {
public:
  static CDebugAudioFifo& Get() {
    static CDebugAudioFifo fifo;
    return fifo;
  }

  void Shutdown() {
    mCollectSamples = false;
    if (mInstalled) {
      CAIInterruptManager::CancelDMACallback(DmaCallback);
      mInstalled = false;
    }
    mFill = 0;
  }

  void Update(int mode, bool menuOpen, int voiceCount) {
    if (mode == 0 || !CAudioSys::mInitialized) {
      Shutdown();
      return;
    }
    if (!mInstalled) {
      memset(mBitmap, 0x19, sizeof(mBitmap));
      mColumn = 0;
      mFill = 0;
      mLastVoiceCount = voiceCount;
      CAIInterruptManager::RunDMACallback(DmaCallback);
      mInstalled = true;
    }
    const bool old = OSDisableInterrupts();
    mCollectSamples = mode == 1 && !menuOpen;
    if (mCollectSamples && mFill > 0)
      UpdateFifoColumn(mFill, voiceCount);
    mFill = 0;
    OSRestoreInterrupts(old);
  }

  template < class Renderer >
  void Draw(Renderer* renderer) {
    if (!mInstalled || !renderer)
      return;
    const CGraphics::CProjectionState projection = CGraphics::GetProjectionState();
    const CTransform4f view = CGraphics::GetViewMatrix();
    const CTransform4f model = CGraphics::GetModelMatrix();
    DCFlushRange(mBitmap, sizeof(mBitmap));
    GXTexObj texture;
    CGX::InitTexObj(&texture, mBitmap, kFifoWidth, kFifoHeight, GX_TF_I8, GX_REPEAT, GX_CLAMP, GX_FALSE);
    CGX::InitTexObjLOD(&texture, GX_NEAR, GX_NEAR, 0.f, 0.f, 0.f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    CGX::InvalidateTexAll();
    CGX::LoadTexObj(&texture, GX_TEXMAP0);
    CTexture::InvalidateTexmap(GX_TEXMAP0);
    CGraphics::DisableAllLights();
    CGraphics::SetOrtho(0.f, 640.f, 480.f, 0.f, -1.f, 1.f);
    CGraphics::SetViewPointMatrix(CTransform4f::Identity());
    renderer->SetModelMatrix(CTransform4f::Identity());
    renderer->SetDepthReadWrite(false, false);
    renderer->SetBlendMode_Replace();
    CGraphics::SetTevOp(kTS_Stage0, CGraphics::kEnvModulate);
    CGraphics::SetTevOp(kTS_Stage1, CGraphics::kEnvPassthru);
    const float u = float(mColumn) / kFifoWidth;
    CGraphics::StreamBegin(kP_TriangleStrip);
    CGraphics::StreamColor(CColor::White());
    CGraphics::StreamTexcoord(u, 1.f);
    CGraphics::StreamVertex(CVector3f(64.f, 0.f, 104.f));
    CGraphics::StreamTexcoord(u, 0.f);
    CGraphics::StreamVertex(CVector3f(64.f, 0.f, 40.f));
    CGraphics::StreamTexcoord(1.f + u, 1.f);
    CGraphics::StreamVertex(CVector3f(576.f, 0.f, 104.f));
    CGraphics::StreamTexcoord(1.f + u, 0.f);
    CGraphics::StreamVertex(CVector3f(576.f, 0.f, 40.f));
    CGraphics::StreamEnd();
    CGraphics::SetTevOp(kTS_Stage0, CGraphics::kEnvPassthru);
    CGraphics::SetProjectionState(projection);
    CGraphics::SetViewPointMatrix(view);
    renderer->SetModelMatrix(model);
    renderer->SetDepthReadWrite(true, true);
  }

private:
  enum { kFifoWidth = 512, kFifoHeight = 64, kDmaBlockBytes = 0x280, kSampleBytes = 0xa00 };
  ATTRIBUTE_ALIGN_DECL(32, uchar mBitmap[kFifoWidth * kFifoHeight]);
  ATTRIBUTE_ALIGN_DECL(32, short mSamples[kSampleBytes / 2]);
  volatile int mFill;
  volatile bool mCollectSamples;
  bool mInstalled;
  int mColumn;
  int mLastVoiceCount;

  CDebugAudioFifo()
  : mFill(0), mCollectSamples(false), mInstalled(false), mColumn(0), mLastVoiceCount(0) {}

  static void DmaCallback() { Get().CollectBlock(); }

  void CollectBlock() {
    if (!mCollectSamples || mFill > kSampleBytes - kDmaBlockBytes)
      return;
    void* block = OSPhysicalToCached(AIGetDMAStartAddr());
    DCInvalidateRange(block, kDmaBlockBytes);
    memcpy(reinterpret_cast< uchar* >(mSamples) + mFill, block, kDmaBlockBytes);
    mFill += kDmaBlockBytes;
  }

  static int FifoPixelOffset(int x, int y) {
    return (x >> 3) * 32 + (y >> 2) * 0x800 + (y & 3) * 8 + (x & 7);
  }

  void SetFifoPixel(int x, int y, uchar value) {
    mBitmap[FifoPixelOffset(x, y)] = value;
  }

  static int SampleMagnitude(short sample) {
    const int value = sample;
    return value < 0 ? -value : value;
  }

  // Proto's scale divides the accumulated magnitudes by byte count, then by 64.
  void UpdateFifoColumn(int bytes, int voiceCount) {
    int sumLeft = 0;
    int sumRight = 0;
    int peakLeft = 0;
    int peakRight = 0;
    for (int i = 0; i < bytes / 2; i += 2) {
      const int left = SampleMagnitude(mSamples[i]);
      const int right = SampleMagnitude(mSamples[i + 1]);
      sumLeft += left;
      sumRight -= right;
      if (left > peakLeft)
        peakLeft = left;
      if (-right < peakRight)
        peakRight = -right;
    }
    const int left = CMath::Clamp(-31, sumLeft / bytes / 64, 31);
    const int right = CMath::Clamp(-31, sumRight / bytes / 64, 31);
    const int highLeft = CMath::Clamp(-31, peakLeft / 64, 31);
    const int highRight = CMath::Clamp(-31, peakRight / 64, 31);
    mColumn = (mColumn + 1) % kFifoWidth;
    for (int y = 0; y < kFifoHeight; ++y)
      SetFifoPixel(mColumn, y, voiceCount > mLastVoiceCount ? 0x4b : 0x19);
    mLastVoiceCount = voiceCount;
    for (int y = right; y < left; ++y)
      SetFifoPixel(mColumn, y + 32, 0x60);
    SetFifoPixel(mColumn, highLeft + 32, 0x32);
    SetFifoPixel(mColumn, highRight + 32, 0x32);
    SetFifoPixel(mColumn, left + 32, 0xff);
    SetFifoPixel(mColumn, right + 32, 0xff);
    SetFifoPixel(mColumn, 32, 0xc0);
    const int sum = left + right;
    for (int y = sum < 0 ? sum : 0; y < (sum > 0 ? sum : 0); ++y)
      SetFifoPixel(mColumn, y + 32, 0xc0);
  }
};

#endif
