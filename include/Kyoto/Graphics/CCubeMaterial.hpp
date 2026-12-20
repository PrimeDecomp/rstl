#ifndef _CCUBEMATERIAL
#define _CCUBEMATERIAL
#include "rstl/RstlVersions.h"
#include "rstl/types.h"

#include "Kyoto/Basics/CBasics.hpp"

#include "Kyoto/Graphics/CModelFlags.hpp"
#include "Kyoto/Math/CVector3f.hpp"
#include "dolphin/gx.h"

enum EStateFlags {
  kStateFlag_KonstValues = (1 << 3),
  kStateFlag_DepthSorting = (1 << 4),
  kStateFlag_AlphaTest = (1 << 5),
  kStateFlag_Reflection = (1 << 6),
  kStateFlag_DepthWrite = (1 << 7),
  kStateFlag_ReflectionSurfaceEye = (1 << 8),
  kStateFlag_ShadowOccluderMesh = (1 << 9),
  kStateFlag_ReflectionIndirectTexture = (1 << 10),
  kStateFlag_Lightmap = (1 << 11),
  kStateFlag_LightmapUvArray = (1 << 13),
  kStateFlag_TextureSlotMask = static_cast< uint >(~kStateFlag_LightmapUvArray),
};

class CCubeSurface;
class CCubeModel;
class CCubeMaterial {
public:
  explicit CCubeMaterial(const void* data) : mData(data) {}
  static void ResetCachedMaterials();
#if defined(ENABLE_DEBUG_TOOLS) && RSTL_ECHOES
  static void SetFullBrightWorld(bool enabled);
#endif
  static void EnsureViewDepStateCached(const CCubeSurface* surface);
  static void EnsureTevsDirect();
  static void KillCachedViewDepState();

  static void UseThermalTevs();
  static void UseNormalTevs();
  static void ResetTransparencyKColor();
  static int GetTransparencyKColor();
  static void ResetExtraTexCoord();
  static uint GetExtraTexCoord();
  static uint GetExtraPostTexMtx();

  const uchar* GetData() const { return static_cast< const uchar* >(mData); }

  uint GetFlags() const { return CBasics::SwapBytes(*reinterpret_cast< const uint* >(GetData())); }
  bool IsFlagSet(const EStateFlags flag) const { return (GetFlags() & flag) != 0; }
  uint GetTextureCount() const { return CBasics::SwapBytes(static_cast< const uint* >(mData)[1]); }

  uint GetVertexDesc() const {
    const uint* words = static_cast< const uint* >(mData);
    return CBasics::SwapBytes(words[GetTextureCount() + 2]);
  }

  // TODO: Figure out wtf is going on here
  uint GetVertexDescLwzx() const {
    return CBasics::SwapBytes(static_cast< const uint* >(mData)[GetTextureCount() + 2]);
  }
#if !RSTL_PRIME1
  // Guessed name. Echoes material masks follow the compressed vertex descriptor.
  u64 GetMaterialMask() const {
#ifdef TARGET_PC
    const uint* words = static_cast< const uint* >(mData) + GetTextureCount() + 3;
    return (static_cast< u64 >(BE_SWAP(words[0])) << 32) | BE_SWAP(words[1]);
#else
    return *reinterpret_cast< const u64* >(static_cast< const uint* >(mData) + GetTextureCount() +
                                           3);
#endif
  }
#endif

  void SetCurrent(const CModelFlags& flags, const CCubeSurface& surface,
                  const CCubeModel& model) const;
  void SetCurrentBlack() const;

  uint GetCompressedBlend() const;

  static const CVector3f& GetViewingReflection() { return sViewingFrom; }

private:
  static void SetupBlendMode(uint blendFactors, const CModelFlags& flags, bool alphaTest);
#if RSTL_PRIME1
  static uint HandleReflection(bool usesTevReg2, GXTexMapID indTexSlot, int indMtxScaleExp,
                               uint tevCount, uint texCount, uint tcgCount, uint finalKColorCount,
                               uint& finalCCFlags, uint& finalACFlags);
#else
  static uint HandleReflection(GXTexMapID indTexSlot, int indMtxScaleExp, uint tevCount,
                               uint texCount, uint tcgCount, uint kColorCount);
#endif

  static const CCubeModel* sLastModelCached;
  static const CCubeModel* sRenderingModel;
  static CVector3f sViewingFrom;
  const void* mData;
};

#endif // _CCUBEMATERIAL
