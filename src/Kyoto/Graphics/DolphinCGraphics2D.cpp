#include "Kyoto/Graphics/CGX.hpp"
#include "Kyoto/Graphics/CGraphics.hpp"
#include "Kyoto/Graphics/CTexture.hpp"

#if RSTL_ECHOES && !RSTL_ECHOES_GC && !IS_TARGET_PC
static const GXVtxDescList skPosColorTexDirect[] = {
    {GX_VA_POS, GX_DIRECT},
    {GX_VA_CLR0, GX_DIRECT},
    {GX_VA_TEX0, GX_DIRECT},
    {GX_VA_NULL, GX_NONE},
};

#endif

bool CGraphics::BeginRender2D(const CTexture& tex) {
  Mtx44 proj;
  MTXOrtho(proj, mViewport.mHeight / 2, -mViewport.mHeight / 2, -mViewport.mWidth / 2,
           mViewport.mWidth / 2, -1.f, -10.f);
  CGX::SetProjection(proj, GX_ORTHOGRAPHIC);
  Mtx mtx;
  MTXIdentity(mtx);
  CGX::LoadPosMtxImmUncached(mtx, GX_PNMTX0);
  mLightsWereOn = mLightActive;
  DisableAllLights();
  CGX::SetVtxDescv(skPosColorTexDirect);
  SetTevStates(6);
  SetTevOp(kTS_Stage0, kEnvModulate);
  tex.Load(GX_TEXMAP0, CTexture::kCM_Repeat);
  return mLightsWereOn != 0;
}

#if !RSTL_PRIME1
void CGraphics::DoRender2D(const CTexture& tex, int x, int y, int texX, int texY, int texW,
                           int texH, int w, int h, const CColor& col) {
  const float width = tex.GetWidth();
  const float height = tex.GetHeight();
  const float s0 = texX / width;
  const float s1 = (texX + texW) / width;
  const float t0 = texY / height;
  const float t1 = (texY + texH) / height;
  const float x1 = x - mViewport.mWidth / 2;
  const float y1 = y - mViewport.mHeight / 2;
  const float x2 = x1 + w;
  const float y2 = y1 + h;

  CGX::Begin(GX_TRIANGLESTRIP, GX_VTXFMT0, 4);
  CGX::Position3f32(x1, y1, 1.f);
  CGX::Color1u32(col.GetColor_u32());
  CGX::TexCoord2f32(s0, t1);
  CGX::Position3f32(x2, y1, 1.f);
  CGX::Color1u32(col.GetColor_u32());
  CGX::TexCoord2f32(s1, t1);
  CGX::Position3f32(x1, y2, 1.f);
  CGX::Color1u32(col.GetColor_u32());
  CGX::TexCoord2f32(s0, t0);
  CGX::Position3f32(x2, y2, 1.f);
  CGX::Color1u32(col.GetColor_u32());
  CGX::TexCoord2f32(s1, t0);
  CGX::End();
}
#endif
