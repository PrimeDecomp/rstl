#ifndef _CCUBESURFACE
#define _CCUBESURFACE

#include "Kyoto/Math/CAABox.hpp"
#include "Kyoto/Math/CUnitVector3f.hpp"
#include "rstl/RstlVersions.h"
#include "rstl/construct.hpp"
#include "rstl/static_assert.hpp"

#if defined(TARGET_PC)
#include "Metaforce/Game/CModelSectionReader.hpp"
#endif

class CCubeModel;
class CCubeSurface {
  friend class CCubeModel;
  friend class CModel;

public:
  struct SSurfaceData {
    CVector3f mCenter;
    uint mMaterialIndex;
    uint mDisplayListSizeAndNormalHint;
    mutable CCubeModel* mParent;
    mutable const void* mNextSurface;
    uint mExtraSize;
#if RSTL_KYOTO_MATERIAL_RECORDS
    CVector3f mNormal;
#else
    CUnitVector3f mNormal;
#endif
#if !RSTL_PRIME1
    short mMatrixBank;
    short x2e_;
#endif
    CAABox mBounds;
#if defined(TARGET_PC)
    const void* displayList;
    uint headerSize;
#endif
  };

#if defined(TARGET_PC)
  static SSurfaceData ReadData(TModelData data, CCubeModel* parent, uint materialCount);
#endif

  CCubeSurface(const void* data) : mData(static_cast< const SSurfaceData* >(data)) {}

  const CVector3f& GetCenter() const { return mData->mCenter; }
#if RSTL_KYOTO_MATERIAL_RECORDS
  const CVector3f& GetNormalHint() const { return mData->mNormal; }
#else
  const CUnitVector3f& GetNormalHint() const { return mData->mNormal; }
#endif
  uint GetMaterialIndex() const { return mData->mMaterialIndex; }
  CAABox GetBounds() const;
#if RSTL_KYOTO_MATERIAL_RECORDS
  uchar GetDrawMaskBitIndex() const; // Guessed name
#endif
  CCubeModel* GetParent() const { return mData->mParent; }
#if !RSTL_PRIME1
  short GetMatrixBank() const { return mData->mMatrixBank; } // Guessed name.
  short GetShadowBank() const { return mData->x2e_; }        // Target-derived grouping key.
#endif
  uint GetDisplayListSize() const { return mData->mDisplayListSizeAndNormalHint & 0x7fffffff; }
  uint GetSurfaceHeaderSize() const {
#if defined(TARGET_PC)
    return mData->headerSize;
#else
    return (sizeof(SSurfaceData) + 7 + mData->mExtraSize) & ~31;
#endif
  }
  const void* GetDisplayList() const {
#if defined(TARGET_PC)
    return mData->displayList;
#else
    return reinterpret_cast< const uchar* >(mData) + GetSurfaceHeaderSize();
#endif
  }
  CCubeSurface GetNextSurface() const { return CCubeSurface(mData->mNextSurface); }
  bool IsValid() const { return mData != nullptr; }

  static const CVector3f skDefaultNormal;
  union {
    uchar* mRawdata;
    const SSurfaceData* mData;
  };
};
CHECK_SIZEOF(CCubeSurface, 4)

#if RSTL_KYOTO_CONSTRUCTION_POLICIES
namespace rstl {
RSTL_DECLARE_TRIVIALLY_CONSTRUCTIBLE(CCubeSurface)
RSTL_DECLARE_DIRECT_CONSTRUCTION(CCubeSurface)
} // namespace rstl
#endif

#endif // _CCUBESURFACE
