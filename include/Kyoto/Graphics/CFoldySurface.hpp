#ifndef _CFOLDYSURFACE
#define _CFOLDYSURFACE

#include "rstl/RstlVersions.h"
#include "rstl/static_assert.hpp"
#include "rstl/types.h"

#include "Kyoto/Math/CVector3f.hpp"
#include "Kyoto/TToken.hpp"

#include "rstl/reserved_vector.hpp"
#include "rstl/single_ptr.hpp"

#include "dolphin/gx/GXEnum.h"

class CModel;
class CModelFlags;
class CTransform4f;

// Guessed name for the model owner that supplies three independently transformed X segments.
class CFoldySurface {
public:
  CFoldySurface(const TToken< CModel >& model, float lowerX, float upperX,
                const CVector3f& lowerOffset, const CVector3f& middleOffset,
                const CVector3f& upperOffset);
  ~CFoldySurface();

  void ResetRenderState() const;
  void SetMaterialCurrent(const CModelFlags& flags) const;
  void DrawDisplayList(int index) const;
  void SetSegmentTransforms(int matrixGroup, const CTransform4f& lower, const CTransform4f& middle,
                            const CTransform4f& upper) const;

private:
  // Guessed names. The attributes that select the matrix of each vertex.
#if RSTL_KYOTO_MATERIAL_RECORDS
  void BuildMatrixIndexAttributes();
  int GetMatrixIndexAttributeCount() const { return mMatrixIndexAttributes.size(); }
  GXAttr GetMatrixIndexAttribute(int index) const { return mMatrixIndexAttributes[index]; }
#else
  void BuildMatrixIndexAttributes() {}
  int GetMatrixIndexAttributeCount() const { return 1; }
  GXAttr GetMatrixIndexAttribute(int) const { return GX_VA_PNMTXIDX; }
#endif

  // Guessed names for the three supported spatial segments.
  enum ESegment {
    kS_LowerX,
    kS_MiddleX,
    kS_UpperX,
    kS_Count,
  };

  TCachedToken< CModel > mModel;
  rstl::single_ptr< CVector3f > mPositions;
  int mVertexCount;
#if RSTL_KYOTO_MATERIAL_RECORDS
  rstl::single_ptr< uchar > mDisplayLists[kS_Count];
#else
  rstl::single_ptr< void > mDisplayLists[kS_Count];
#endif
  uint mDisplayListSize;
#if RSTL_KYOTO_MATERIAL_RECORDS
  rstl::reserved_vector< GXAttr, 9 > mMatrixIndexAttributes; // Guessed name
#endif
};
CHECK_SIZEOF(CFoldySurface, RSTL_KYOTO_MATERIAL_RECORDS ? 0x4c : 0x24)

#endif // _CFOLDYSURFACE
