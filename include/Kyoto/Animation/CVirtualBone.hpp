#ifndef _CVIRTUALBONE
#define _CVIRTUALBONE
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"
#include "rstl/macros.hpp"

#include "Kyoto/Animation/CSegId.hpp"
#include "Kyoto/Math/CMatrix3f.hpp"
#include "Kyoto/Math/CTransform4f.hpp"

#include "rstl/reserved_vector.hpp"

#include "dolphin/mtx.h"

struct SSkinWeighting {
  CSegId mId;
  float mWeight;
  explicit SSkinWeighting(CInputStream& in)
#if RSTL_ECHOES
  : mId(in.Get< int >())
  , mWeight(in.Get< float >())
#else
  : mId((uchar)in.ReadLong())
  , mWeight(in.ReadFloat())
#endif
  {}
};
CHECK_SIZEOF(SSkinWeighting, 0x8)

class CPoseAsTransforms;
// Guessed name. GPU matrix records occupy three cache lines.
struct SSkinningMatrices {
  Mtx mPosition;
  float mNormal[3][3];
} ATTRIBUTE_ALIGN(32);
CHECK_SIZEOF(SSkinningMatrices, 0x60)

class CPoseAsTransforms_Linear;

// What the matrix builders take after the pose: the bone points, when the pose does not store them,
// and the destination, when it is not the bone itself.
#if RSTL_PRIME1
#define VIRTUAL_BONE_PARAMS const CVector3f* points
#define VIRTUAL_BONE_ARGS points
#elif RSTL_KYOTO_ANIMATION_ASSET_SETS
#define VIRTUAL_BONE_PARAMS CTransform4f& out
#define VIRTUAL_BONE_ARGS out
#else
#define VIRTUAL_BONE_PARAMS const CVector3f *points, CTransform4f &out
#define VIRTUAL_BONE_ARGS points, out
#endif

class CVirtualBone {
public:
  // Guessed name
#if RSTL_PRIME1
  typedef CPoseAsTransforms TPose;
#else
  typedef CPoseAsTransforms_Linear TPose;
#endif
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  typedef uint TVertexCount;
#else
  typedef int TVertexCount;
#endif
  explicit CVirtualBone(CInputStream& in);
  void BuildAccumulatedTransform(const TPose& pose, VIRTUAL_BONE_PARAMS) const;
  void BuildFinalPosMatrix(const TPose& pose, VIRTUAL_BONE_PARAMS) const;
  const rstl::reserved_vector< SSkinWeighting, 3 >& GetWeights() const { return mWeights; }
  TVertexCount GetNumIndices() const { return mVertexCount; }
#if RSTL_PRIME1
  const CTransform4f& GetTransform() const { return mXf; }
#endif

  void BuildPoints(const ushort*, volatile void*, int) const;
  void BuildNormals(const ushort*, volatile void*, int) const;
  void BuildNormals(const CVector3f*, CVector3f*, int) const;
  // Guessed name.
  void BuildSkinningMatrices(const CTransform4f& xf, SSkinningMatrices& out,
                             const bool uniformScale) const;

private:
  rstl::reserved_vector< SSkinWeighting, 3 > mWeights;
  TVertexCount mVertexCount;
#if RSTL_PRIME1
  mutable CTransform4f mXf;
  mutable CMatrix3f mRotation;
#endif
};
CHECK_SIZEOF(CVirtualBone, RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x20 : RSTL_PRIME1 ? 0x74 : 0x20)

#endif // _CVIRTUALBONE
