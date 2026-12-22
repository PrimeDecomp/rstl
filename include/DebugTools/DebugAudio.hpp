#ifndef _DEBUGTOOLS_DEBUGAUDIO
#define _DEBUGTOOLS_DEBUGAUDIO

#include "Kyoto/Audio/CSfxManager.hpp"
#include "Kyoto/Graphics/CGraphics.hpp"
#include "Kyoto/Math/CMath.hpp"
#include "Kyoto/Text/CFont.hpp"

#include <stdio.h>

class CDebugAudio {
public:
  static const CSfxManager::CSfxChannel* CurrentChannel() {
    const int channel = CSfxManager::mCurrentChannel;
    return channel >= 0 && channel < CSfxManager::kSC_Count
               ? &CSfxManager::mChannels[channel] : nullptr;
  }

  static bool IsPlaying(const CSfxManager::CBaseSfxWrapper* voice) {
    return voice && !voice->Available() && voice->IsActive() && voice->IsPlaying();
  }

  static int ReportVoices(void (*report)(void*, const char*), void* context) {
    const CSfxManager::CSfxChannel* channel = CurrentChannel();
    if (!channel)
      return 0;
    int count = 0;
    char text[128];
    for (int i = 0; i < channel->mSounds.size(); ++i) {
      CSfxManager::CBaseSfxWrapper* voice = channel->mSounds[i];
      if (!IsPlaying(voice))
        continue;
      ++count;
      if (report) {
        sprintf(text, "SFX %04X  Voice %08X  %s  Priority %d  Rank %d  Area %d",
                uint(voice->GetSfxId()), uint(voice->GetVoice()), voice->IsLooped() ? "Loop" : "OneShot",
                voice->GetPriority(), voice->GetRank(), voice->GetArea());
        report(context, text);
      }
    }
    if (report) {
      sprintf(text, "Audio channel %d: %d playing voices", int(CSfxManager::mCurrentChannel), count);
      report(context, text);
    }
    return count;
  }

  template < class Renderer >
  static void DrawEmitterRange(Renderer* renderer, const CVector3f& position, float radius) {
    if (radius <= 0.f)
      return;
    for (int plane = 0; plane < 3; ++plane) {
      renderer->PrimColor(plane == 0 ? CColor(0.5f, 0.5f, 0.8f, 1.f)
                                    : plane == 1 ? CColor(0.5f, 0.8f, 0.5f, 1.f)
                                                 : CColor(0.8f, 0.5f, 0.5f, 1.f));
      renderer->BeginLineStrip(25);
      for (int i = 0; i <= 24; ++i) {
        const float angle = float(i) * 0.2617994f;
        const float x = radius * CMath::FastCosR(angle);
        const float y = radius * CMath::FastSinR(angle);
        renderer->PrimVertex(position + (plane == 0 ? CVector3f(x, y, 0.f)
                                          : plane == 1 ? CVector3f(0.f, x, y) : CVector3f(x, 0.f, y)));
      }
      renderer->EndPrimitive();
    }
  }

  template < class Renderer, class Camera >
  static void DrawSoundPositions(Renderer* renderer, const Camera& camera, int mode, uint frame) {
    const CSfxManager::CSfxChannel* channel = CurrentChannel();
    if (mode == 0 || channel == nullptr)
      return;
    CFont font(0.85f);
    for (int i = 0; i < CSfxManager::mEmitterWrapperPool.size(); ++i) {
      CSfxManager::CSfxEmitterWrapper& voice = CSfxManager::mEmitterWrapperPool[i];
      if (voice.Available())
        continue;
      const int index = voice.GetSfxHandle().GetIndex();
      if (index < 0 || index >= channel->mSounds.size() || channel->mSounds[index] != &voice ||
          !IsPlaying(&voice))
        continue;
      const CAudioSys::C3DEmitterParmData& emitter = voice.GetEmitter();
      renderer->SetDepthReadWrite(true, false);
      renderer->SetBlendMode_AlphaBlended();
      if (mode >= 2)
        DrawEmitterRange(renderer, emitter.mPos, emitter.mMaxDist);
      // Proto draws a faint large flag every frame and a smaller flashing flag.
      renderer->SetDepthReadWrite(false, false);
      for (int pass = 0; pass < 2; ++pass) {
        if (pass == 0 && (frame & 3) != 0)
          continue;
        const float scale = pass == 0 ? 0.5f : 2.f;
        renderer->PrimColor(pass == 0 ? CColor(1.f, 0.7f, 0.1f, 0.5f)
                                      : CColor(1.f, 1.f, 0.2f, 0.068f));
        renderer->BeginPrimitive(Renderer::kPT_Triangles, 6);
        renderer->PrimVertex(emitter.mPos);
        renderer->PrimVertex(emitter.mPos + CVector3f(0.2f, 0.f, 0.4f) * scale);
        renderer->PrimVertex(emitter.mPos + CVector3f(-0.2f, 0.f, 0.4f) * scale);
        renderer->PrimVertex(emitter.mPos);
        renderer->PrimVertex(emitter.mPos + CVector3f(0.f, 0.2f, 0.4f) * scale);
        renderer->PrimVertex(emitter.mPos + CVector3f(0.f, -0.2f, 0.4f) * scale);
        renderer->EndPrimitive();
      }
      if (mode == 3) {
        const CVector3f screen = camera.ConvertToScreenSpace(emitter.mPos);
        if (screen.GetZ() < 1.f && screen.GetX() > -1.f && screen.GetX() < 1.f &&
            screen.GetY() > -1.f && screen.GetY() < 1.f) {
          const CViewport& viewport = CGraphics::GetViewport();
          const int x = int((screen.GetX() + 1.f) * 0.5f * viewport.mWidth) + 9;
          const int y = int((screen.GetY() + 1.f) * 0.5f * viewport.mHeight) + 11;
          char text[64];
          sprintf(text, "SFX %04X  Range %.1f", uint(emitter.mSfxId), emitter.mMaxDist);
          renderer->SetDepthReadWrite(false, false);
          font.DrawString(text, x + 1, y - 1, CColor::Black());
          font.DrawString(text, x, y, CColor::White());
        }
      }
    }
  }
};

#endif
