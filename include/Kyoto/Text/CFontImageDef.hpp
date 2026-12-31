#ifndef _CFONTIMAGEDEF
#define _CFONTIMAGEDEF
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Graphics/CTexture.hpp"
#include "Kyoto/Math/CVector2f.hpp"
#include "Kyoto/TToken.hpp"
#if RSTL_RETAIL_CORRUPTION
#include "rstl/optional_object.hpp"
#endif
#include "rstl/vector.hpp"

class CTexture;
class CVector2f;
class CFontImageDef {
public:
  CFontImageDef(const TToken< CTexture >& texture, const CVector2f& cropFactor);
  CFontImageDef(const rstl::vector< TToken< CTexture > >& texture, float fps,
                const CVector2f& cropFactor);

  bool IsLoaded() const;
  const rstl::vector< TToken< CTexture > >& GetImages() const { return mTextures; }
  float GetFps() const { return mFPS; }
  const CVector2f& GetScale() const { return mCropFactor; }
  int GetMonoWidth() const {
    TToken< CTexture > tex = mTextures[0];
    return tex->GetWidth() * mCropFactor.GetX();
  }
  int GetMonoHeight() const {
    TToken< CTexture > tex = mTextures[0];
    return tex->GetHeight() * mCropFactor.GetY();
  }
#if RSTL_VERSION < RSTL_GM8P_00 || RSTL_VERSION >= RSTL_R32J || RSTL_RETAIL_CORRUPTION
  int GetWidth() const { return GetMonoWidth(); }
  int GetHeight() const {
    TToken< CTexture > tex = mTextures[0];
    return tex->GetHeight() * mCropFactor.GetY();
  }
#else
  int GetWidth() const;
  int GetHeight() const;
#endif

  int CalculateBaseline() const;
  int CalculateHeight() const;

private:
  float mFPS;
  rstl::vector< TToken< CTexture > > mTextures;
  CVector2f mCropFactor;
#if RSTL_RETAIL_CORRUPTION
  rstl::optional_object< TToken< CTexture > > mAlternateTexture;
#endif
};

CHECK_SIZEOF(CFontImageDef, RSTL_RETAIL_CORRUPTION ? 0x24 : 0x1c)

#endif // _CFONTIMAGEDEF
