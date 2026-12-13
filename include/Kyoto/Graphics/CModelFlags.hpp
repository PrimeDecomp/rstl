#ifndef _CMODELFLAGS
#define _CMODELFLAGS
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "rstl/types.h"

#include "Kyoto/Graphics/CColor.hpp"

#if defined(__MWERKS__) && RSTL_KYOTO_MODEL_FLAGS_CPP_EXTENSIONS
#pragma cpp_extensions on
#endif

class CModelFlags {
public:
  enum ETrans {
    kT_Opaque = 0,
    kT_One = 1, // ?
    kT_Two = 2, // ?
#if !RSTL_KYOTO_MODEL_FLAGS_VISIBILITY
    kT_Three = 3, // ?
#endif
    kT_ColorLerp = 3, // Guessed name; two-stage TEV color interpolation.
#if RSTL_KYOTO_MODEL_FLAGS_VISIBILITY
    kT_ThresholdAlpha = 4, // Guessed name
    kT_Unknown5 = 5,
    kT_Blend = 6,
    kT_Additive = 8,
    kT_Additive2 = 9,
#else
    kT_Four = 4, // ?
    kT_Blend = 5,
    kT_Additive = 7,
    kT_Additive2 = 8,
#endif
  };
  enum EFlags {
    kF_Nothing = 0,
#if RSTL_KYOTO_MODEL_FLAGS_VISIBILITY
    kF_NoDepthCompare = 0x1,
    kF_NoDepthUpdate = 0x2,
#else
    kF_DepthCompare = 0x1,
    kF_DepthUpdate = 0x2,
#endif
    kF_NoTextureLock = 0x4,
    kF_DepthGreater = 0x8,
    kF_DepthNonInclusive = 0x10,
    kF_DrawNormal = 0x20,
    kF_ThermalUnsortedOnly = 0x40,
    kF_Unknown80 = 0x80,
    kF_Unknown100 = 0x100,
    kF_Unknown200 = 0x200,
    kF_Unknown400 = 0x400,
#if RSTL_KYOTO_MODEL_FLAGS_VISIBILITY
    kF_ForceDepthUpdate = 0x2000, // Guessed name
    kF_Unknown4000 = 0x4000,
#endif
  };

  CModelFlags(RSTL_PRIME1_CONST ETrans trans, RSTL_PRIME1_CONST float rgba);
  CModelFlags(RSTL_PRIME1_CONST ETrans trans, const CColor& color)
  : mBlendMode(trans)
  , mMatSetIdx(0)
#if RSTL_KYOTO_MODEL_FLAGS_VISIBILITY
  , mFlags(0)
  , mDisabledVisibility(0)
  , mEnabledVisibility(0)
#else
  , mFlags(kF_DepthCompare | kF_DepthUpdate)
#endif
  , mColor(color) {
  }
  CModelFlags(const uchar blendMode, const uchar shadIdx, const uint flags, const CColor& col)
  : mBlendMode(blendMode)
  , mMatSetIdx(shadIdx)
  , mFlags(flags)
#if RSTL_KYOTO_MODEL_FLAGS_VISIBILITY
  , mDisabledVisibility(0)
  , mEnabledVisibility(0)
#endif
  , mColor(col) {
  }
  CModelFlags(ETrans blendMode, uchar shadIdx, EFlags flags, const CColor& col)
  : mBlendMode(blendMode)
  , mMatSetIdx(shadIdx)
  , mFlags(flags)
#if RSTL_KYOTO_MODEL_FLAGS_VISIBILITY
  , mDisabledVisibility(0)
  , mEnabledVisibility(0)
#endif
  , mColor(col) {
  }
  CModelFlags(const CModelFlags& flags, RSTL_PRIME1_CONST uint otherFlags)
  : mBlendMode(flags.mBlendMode)
  , mMatSetIdx(flags.mMatSetIdx)
  , mFlags(otherFlags)
#if RSTL_KYOTO_MODEL_FLAGS_VISIBILITY
  , mDisabledVisibility(flags.mDisabledVisibility)
  , mEnabledVisibility(flags.mEnabledVisibility)
#endif
  , mColor(flags.mColor) {
  }
  CModelFlags(const CModelFlags& flags, RSTL_PRIME1_CONST bool b /* TODO what's this? */,
              RSTL_PRIME1_CONST int shaderSet)
#if RSTL_KYOTO_MODEL_FLAGS_VISIBILITY
  : mBlendMode(flags.mBlendMode)
  , mMatSetIdx(shaderSet)
  , mFlags(flags.mFlags)
  , mDisabledVisibility(flags.mDisabledVisibility)
  , mEnabledVisibility(flags.mEnabledVisibility)
#else
  : mBlendMode(flags.GetBlendMode())
  , mMatSetIdx(shaderSet)
  , mFlags(flags.GetOtherFlags())
#endif
  , mColor(flags.mColor) {
  }
  CModelFlags(const CModelFlags& flags, ETrans trans, CColor color)
  : mBlendMode(trans)
  , mMatSetIdx(flags.mMatSetIdx)
  , mFlags(flags.mFlags)
#if RSTL_KYOTO_MODEL_FLAGS_VISIBILITY
  , mDisabledVisibility(flags.mDisabledVisibility)
  , mEnabledVisibility(flags.mEnabledVisibility)
#endif
  , mColor(color) {
  }

#if RSTL_PRIME1
  CModelFlags& operator=(const CModelFlags& other) {
    mBlendMode = other.GetBlendMode();
    mMatSetIdx = other.mMatSetIdx;
    mFlags = other.GetOtherFlags();
    mColor = other.GetColor();
    return *this;
  }
#endif

  CModelFlags UseShaderSet(int matSet) const { return CModelFlags(*this, false, matSet); }
  CModelFlags DontLoadTextures() const {
    return CModelFlags(*this, GetOtherFlags() | kF_NoTextureLock);
  }
  // Guessed name
  CModelFlags AddFlags(uint flags) const { return CModelFlags(*this, GetOtherFlags() | flags); }
#if RSTL_KYOTO_MODEL_FLAGS_VISIBILITY
  // Guessed name
  CModelFlags DisableVisibility(int index) const {
    const ushort mask = 1 << index;
    return CModelFlags(*this, mEnabledVisibility,
                       static_cast< ushort >(mDisabledVisibility | mask));
  }
  // Guessed names; the depth test and the depth write have separate overrides.
  CModelFlags DepthCompare(bool compare) const {
    return CModelFlags(*this,
                       compare ? (mFlags & ~kF_NoDepthCompare) : (mFlags | kF_NoDepthCompare));
  }
  CModelFlags DepthUpdate(bool update) const {
    return CModelFlags(*this, update ? ((mFlags & ~kF_NoDepthUpdate) | kF_ForceDepthUpdate)
                                     : ((mFlags & ~kF_ForceDepthUpdate) | kF_NoDepthUpdate));
  }
#endif

#if RSTL_KYOTO_MODEL_FLAGS_VISIBILITY
  CModelFlags DepthCompareUpdate(bool compare, bool update) const {
    CModelFlags flags = *this;
    if (!compare) {
      flags = flags.DepthCompare(false);
    }
    if (!update) {
      flags = flags.DepthUpdate(false);
    }
    return flags;
  }
#else
  CModelFlags DepthCompareUpdate(const bool compare, const bool update) const {
    const uint newFlags = static_cast< uint >(compare) | (static_cast< uint >(update) << 1);
    return CModelFlags(*this, (mFlags & ~(kF_DepthCompare | kF_DepthUpdate)) | newFlags);
  }
  // Guessed name; keeps the depth compare and turns the depth update off.
  CModelFlags DepthCompareOnly() const {
    const char blendMode = GetBlendMode();
    const char matSetIdx = GetMatSetIdx();
    return CModelFlags(blendMode, matSetIdx,
                       (GetOtherFlags() & ~(kF_DepthCompare | kF_DepthUpdate)) | kF_DepthCompare,
                       mColor);
  }
#endif
  CModelFlags DepthBackwards() const {
#if RSTL_PRIME1
    const uint flags = GetOtherFlags() | kF_DepthGreater;
    return CModelFlags(GetTrans(), mMatSetIdx, flags, mColor);
#elif RSTL_KYOTO_MODEL_FLAGS_VISIBILITY
    return CModelFlags(
        *this, (GetOtherFlags() & ~(kF_NoDepthCompare | kF_DepthNonInclusive | kF_Unknown100)) |
                   kF_DepthGreater | kF_Unknown200);
#elif RSTL_KYOTO_MODEL_FLAGS_DEPTH_BACKWARDS_SET_ONLY
    return CModelFlags(GetBlendMode(), mMatSetIdx, GetOtherFlags() | kF_DepthGreater, mColor);
#else
    return CModelFlags(GetBlendMode(), mMatSetIdx,
                       (GetOtherFlags() & ~kF_Unknown100) | kF_DepthGreater | kF_Unknown200,
                       mColor);
#endif
  }
  // Guessed name; the counterpart of DepthBackwards used when drawing the sky ripple.
  CModelFlags DepthForwards() const {
    return CModelFlags(*this, (GetOtherFlags() & ~(
#if RSTL_KYOTO_MODEL_FLAGS_VISIBILITY
                                                      kF_NoDepthCompare |
#endif
                                                      kF_DepthGreater | kF_DepthNonInclusive)) |
                                  kF_Unknown100 | kF_Unknown200);
  }
  CModelFlags DrawNormal(bool draw) const {
    return CModelFlags(*this, draw ? mFlags | kF_DrawNormal : mFlags & ~kF_DrawNormal);
  }

  const uchar GetBlendMode() const { return mBlendMode; }
  RSTL_PRIME1_CONST ETrans GetTrans() const {
#if RSTL_PRIME1
    return static_cast< ETrans >(mBlendModeChar);
#else
    return static_cast< ETrans >(mBlendMode);
#endif
  }
  // Reads the blend mode as a signed byte (lbz + extsb into one register); a value cast to
  // signed char splits that into two registers instead.
  ETrans GetTransSigned() const {
    return static_cast< ETrans >(*reinterpret_cast< const signed char* >(&mBlendMode));
  }
  // The shader set is stored as an unsigned byte but read back sign-extended, in one register.
  RSTL_PRIME1_CONST int GetShaderSet() const {
#if RSTL_KYOTO_MODEL_FLAGS_VISIBILITY
    return static_cast< signed char >(mMatSetIdx);
#else
    return *reinterpret_cast< const signed char* >(&mMatSetIdx);
#endif
  }
  const uchar GetMatSetIdx() const { return mMatSetIdx; } // Guessed name
  RSTL_PRIME1_CONST CColor GetColor() const { return mColor; }
#if RSTL_PRIME1
  const int GetOtherFlags() const { return mFlags; }
#elif RSTL_KYOTO_MODEL_FLAGS_VISIBILITY
  uint GetOtherFlags() const { return mFlags; }
#else
  const ushort GetOtherFlags() const { return mFlags; }
#endif
#if RSTL_KYOTO_MODEL_FLAGS_VISIBILITY
  uint GetDisabledVisibility() const { return mDisabledVisibility; } // Guessed name
  uint GetEnabledVisibility() const { return mEnabledVisibility; }   // Guessed name
#endif

  const CColor& GetColorRef() const { return mColor; }
  void SetColor(const CColor& color) { mColor = color; }

  bool operator==(const CModelFlags& other) const {
    // TODO: cast to char for extsb; see CScriptActor::PreRender
    return static_cast< char >(mBlendMode) == static_cast< char >(other.mBlendMode) &&
           static_cast< char >(mMatSetIdx) == static_cast< char >(other.mMatSetIdx) &&
           mFlags == other.mFlags && mColor == other.mColor;
  }

  static CModelFlags Normal() { return CModelFlags(kT_Opaque, 1.f); }
  static CModelFlags AlphaBlended(RSTL_PRIME1_CONST float alpha) {
    return CModelFlags(kT_Blend, alpha);
  }
  static CModelFlags AlphaBlended(const CColor& color) { return CModelFlags(kT_Blend, color); }
  static CModelFlags AlphaBlendedDepthCompareUpdate(const float alpha, const bool compare,
                                                    const bool update) {
    return AlphaBlended(alpha).DepthCompareUpdate(compare, update);
  }
  static CModelFlags AlphaBlendedDepthCompareUpdate(const CColor& color, const bool compare,
                                                    const bool update) {
    return AlphaBlended(color).DepthCompareUpdate(compare, update);
  }
  static CModelFlags Additive(RSTL_PRIME1_CONST float f) { return CModelFlags(kT_Additive, f); }
  static CModelFlags Additive(const CColor& color) { return CModelFlags(kT_Additive, color); }
  static CModelFlags AdditiveDepthCompareUpdate(const CColor& color, const bool compare,
                                                const bool update) {
    return Additive(color).DepthCompareUpdate(compare, update);
  }
  static CModelFlags AdditiveRGB(const CColor& color) { return CModelFlags(kT_Additive2, color); }
  static CModelFlags ColorModulate(const CColor& color) { return CModelFlags(kT_One, color); }

#if RSTL_KYOTO_MODEL_FLAGS_VISIBILITY
private:
  CModelFlags(const CModelFlags& flags, ushort enabledVisibility, ushort disabledVisibility)
  : mBlendMode(flags.mBlendMode)
  , mMatSetIdx(flags.mMatSetIdx)
  , mFlags(flags.mFlags)
  , mDisabledVisibility(disabledVisibility)
  , mEnabledVisibility(enabledVisibility)
  , mColor(flags.mColor) {}

public:
#endif
#if RSTL_PRIME1
  union {
    uchar mBlendMode;
    char mBlendModeChar; // Read by GetTrans.
  };
  mutable char mMatSetIdx;
#else
  // Unknown; copied as one word.
  union {
    uchar x0_[4];
    uint x0w_;
  };
  uchar mBlendMode;
  uchar mMatSetIdx;
#endif
  ushort mFlags;
#if RSTL_KYOTO_MODEL_FLAGS_VISIBILITY
  ushort mDisabledVisibility; // Guessed name
  ushort mEnabledVisibility;  // Guessed name
#endif
  CColor mColor;
};
CHECK_SIZEOF(CModelFlags, RSTL_PRIME1                         ? 0x8
                          : RSTL_KYOTO_MODEL_FLAGS_VISIBILITY ? 0x10
                                                              : 0xc)

inline CModelFlags::CModelFlags(RSTL_PRIME1_CONST ETrans trans, RSTL_PRIME1_CONST float rgba)
: mBlendMode(trans)
, mMatSetIdx(0)
#if RSTL_KYOTO_MODEL_FLAGS_VISIBILITY
, mFlags(0)
, mDisabledVisibility(0)
, mEnabledVisibility(0)
#else
, mFlags(kF_DepthCompare | kF_DepthUpdate)
#endif
, mColor(1.f, 1.f, 1.f, rgba) {
}
#if defined(__MWERKS__) && RSTL_KYOTO_MODEL_FLAGS_CPP_EXTENSIONS
#pragma cpp_extensions reset
#endif

#endif // _CMODELFLAGS
