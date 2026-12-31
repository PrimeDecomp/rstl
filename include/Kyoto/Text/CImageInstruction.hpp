#ifndef _CIMAGEINSTRUCTION
#define _CIMAGEINSTRUCTION
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Text/CFontImageDef.hpp"
#include "Kyoto/Text/CInstruction.hpp"

class CImageInstruction : public CInstruction {
public:
#if RSTL_RETAIL_CORRUPTION
  explicit CImageInstruction(const CFontImageDef& image, int imageIndex = -1)
  : mImage(image), mImageIndex(imageIndex) {}
#else
  explicit CImageInstruction(const CFontImageDef& image) : mImage(image) {}
#endif

  // CInstruction
  void Invoke(CFontRenderState& state, CTextRenderBuffer* buf) const override;
  void GetAssets(rstl::vector< CToken >& assetsOut) const override;

  uint GetAssetCount() const override { return mImage.GetImages().size(); }

private:
  CFontImageDef mImage;
#if RSTL_RETAIL_CORRUPTION
  int mImageIndex;
#endif
};

CHECK_SIZEOF(CImageInstruction, RSTL_RETAIL_CORRUPTION ? 0x2c : 0x20)

#endif // _CIMAGEINSTRUCTION
