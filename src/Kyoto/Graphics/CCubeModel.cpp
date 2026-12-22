#include "Kyoto/Graphics/CCubeModel.hpp"
#include "rstl/macros.hpp"
#include "Kyoto/Basics/CBasics.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Graphics/CCubeSurface.hpp"
#include "Kyoto/Graphics/CGX.hpp"
#include "Kyoto/Graphics/CGX_Impl.hpp" // IWYU pragma: keep

#include "Kyoto/Graphics/CGraphics.hpp"
#include "Kyoto/Graphics/CTexture.hpp"
#include "Kyoto/Math/CVector2f.hpp"
#include "Kyoto/Platform.h"
#include "Kyoto/ByteOrder.hpp"
#include "dolphin/gx/GXVert.h"

#include "string.h"

#if RSTL_PRIME1
static bool sDrawingOccluders = false;

#define GET_MATERIAL_FROM_SURFACE(surface) GetMaterialByIndex(surface.GetMaterialIndex())
#else
#if RSTL_KYOTO_MATERIAL_RECORDS
#define OCCLUDER_FLAG 0x100
#define MATERIAL_FLAGS(material) material.mHeader.mFlags
// Guessed name; bit 0x100 rejects material flags.
static uint sSkippedMaterialFlags = 0x100;
// Guessed name; every texture coordinate array uses the unpacked coordinates.
enum { kFirstUnpackedTexCoord = 0 };
#else
#define OCCLUDER_FLAG kStateFlag_ShadowOccluderMesh
#define MATERIAL_FLAGS(material) material.GetFlags()
// Guessed name; bits 0x200 and 0x8000 reject material flags.
static uint sSkippedMaterialFlags = 0x8200;
#endif

#define GET_MATERIAL_FROM_SURFACE(surface) GetMaterial(surface)
#endif

#if RSTL_KYOTO_MATERIAL_RECORDS
bool CCubeModel::sDrawingWireframe = false;
#else
static bool sDrawingWireframe = false;
#endif
bool CCubeModel::sUsingPackedLightmaps = false;
#if !RSTL_KYOTO_MATERIAL_RECORDS
// Guessed name; the first array can hold packed lightmap coordinates.
enum { kFirstUnpackedTexCoord = 1 };
#endif

#if !RSTL_KYOTO_MATERIAL_RECORDS
inline uint GetMaterialOffset(const uchar* materialData, const int idx) {
  materialData += (idx * 4);
  return CBasics::SwapBytes(*reinterpret_cast< const uint* >(materialData - 4));
}
#endif

#if RSTL_PRIME1 || RSTL_KYOTO_MATERIAL_RECORDS
#define SURFACE_DATA(surface) static_cast< CCubeSurface::SSurfaceData* >(surface)
#else
#define SURFACE_DATA(surface) (surface).mData
#endif

#if IS_TARGET_PC
CCubeModel::CCubeModel(std::span< const TModelData > surfaces,
                       rstl::vector< TCachedToken< CTexture > >* textures, TModelData materialData,
                       const SModelArrays& arrays, const CAABox& bounds, const uchar flags,
                       const bool texturesLoaded, const uint idx)
: mInstance(materialData, arrays)
#elif RSTL_KYOTO_MATERIAL_RECORDS
CCubeModel::CCubeModel(CSimplePool* pool, rstl::vector< void* >* surfaces, const void* materialData,
                       const void* positions, const void* normals, const void* colors,
                       const void* uvs, const CAABox& bounds, const uchar flags,
                       const bool texturesLoaded, const uint idx)
: mInstance(*surfaces, materialData, positions, normals, colors, uvs)
, mMaterials(CMaterialDataFactory::BuildMaterialRecords(materialData))
, mTextureState(mMaterials, pool)
#else
CCubeModel::CCubeModel(SurfaceList* surfaces, rstl::vector< TCachedToken< CTexture > >* textures,
                       const void* materialData, const void* positions, const void* normals,
                       const void* colors, const void* uvs, const void* compressedUvs,
                       const CAABox& bounds, const uchar flags, const bool texturesLoaded,
                       const uint idx)
: mInstance(*surfaces, materialData, positions, normals, colors, uvs, compressedUvs)
#endif
#if !RSTL_KYOTO_MATERIAL_RECORDS
, mTextures(textures)
#endif
, mBounds(bounds)
, mFirstUnsorted(nullptr)
, mFirstSorted(nullptr)
, mLoadTextures(static_cast< uchar >(!texturesLoaded))
, mVisible(false)
#if !RSTL_PRIME1
, x40_(0)
#endif

, mFlags(flags)
, mIdx(idx)
#if !RSTL_PRIME1 && !RSTL_KYOTO_MATERIAL_RECORDS
, mMaterialOffsets(nullptr)
, mMaterialData(nullptr)
#endif
{
#if !RSTL_PRIME1 && !RSTL_KYOTO_MATERIAL_RECORDS
  CacheMaterialData();
#endif

#if defined(TARGET_PC)
  const uint materialCount = ValidateModelMaterials(materialData);
  mSurfaces.reserve(surfaces.size());
  for (auto data : surfaces) {
    mSurfaces.push_back(CCubeSurface::ReadData(data, this, materialCount));
  }
  for (int i = mSurfaces.size(); i > 0; --i) {
    auto& data = mSurfaces[i - 1];
    auto& first = GetMaterialByIndex(data.mMaterialIndex).IsFlagSet(kStateFlag_DepthSorting)
                      ? mFirstSorted
                      : mFirstUnsorted;
    data.mNextSurface = first.mRawdata;
    first = CCubeSurface(&data);
  }
#else
  SurfaceList& surf = mInstance.Surfaces();

  for (AUTO(it, surf.begin()); it != surf.end(); ++it) {
    AUTO(data, SURFACE_DATA(*it));
    data->mParent = this;
  }

  for (int i = surf.size(); i > 0; i--) {
#if !RSTL_KYOTO_MATERIAL_RECORDS
    RSTL_ECHOES_CONST
#endif
    SurfaceListType& surface = surf[i - 1];
#if RSTL_KYOTO_MATERIAL_RECORDS
    if (GetMaterial(CCubeSurface(surface)).GetFlags() & 0x28) {
      SURFACE_DATA(surface)->mNextSurface = mFirstSorted.mData;
      mFirstSorted.mData = SURFACE_DATA(surface);
    }
#elif RSTL_PRIME1
    uint materialIndex = static_cast< CCubeSurface::SSurfaceData* >(surface)->mMaterialIndex;
    if (GetMaterialByIndex(materialIndex).IsFlagSet(kStateFlag_DepthSorting)) {
      static_cast< CCubeSurface::SSurfaceData* >(surface)->mNextSurface = mFirstSorted.mRawdata;
      mFirstSorted.mRawdata = static_cast< uchar* >(surface);
    }
#else
    if (GetMaterial(surface).IsFlagSet(kStateFlag_DepthSorting)) {
      surface.mData->mNextSurface = mFirstSorted.mData;
      mFirstSorted = surface;
    }
#endif
    else {
#if RSTL_KYOTO_MATERIAL_RECORDS
      SURFACE_DATA(surface)->mNextSurface = mFirstUnsorted.mData;
      mFirstUnsorted.mData = SURFACE_DATA(surface);
#elif RSTL_PRIME1
      static_cast< CCubeSurface::SSurfaceData* >(surface)->mNextSurface = mFirstUnsorted.mRawdata;
      mFirstUnsorted.mRawdata = static_cast< uchar* >(surface);
#else
      surface.mData->mNextSurface = mFirstUnsorted.mData;
      mFirstUnsorted = surface;
#endif
    }
  }
#endif

#if RSTL_KYOTO_MATERIAL_RECORDS
  if (mLoadTextures) {
    mTextureState.LockTextures();
    mTextureState.TryCacheTextures();
  }
#endif
}

#if !RSTL_KYOTO_MATERIAL_RECORDS
void CCubeModel::MakeTexturesFromMats(TModelData data,
                                      rstl::vector< TCachedToken< CTexture > >& textures,
                                      IObjectStore& store, const bool cache) {
#if defined(TARGET_PC)
  ValidateModelMaterials(data);
#endif
  const uint* textureIds = static_cast< const uint* >(GetModelDataPointer(data));
  const uint textureCount =
      CBasics::SwapBytes(*static_cast< const int* >(GetModelDataPointer(data)));
  textureIds++;
  textures.reserve(textureCount);

  for (int i = 0; i < textureCount; i++) {
    IF_RSTL_PRIME1_ELSE(textures.push_back, textures.push_back_unsafe)(
        store.GetObj(SObjectTag('TXTR', CBasics::SwapBytes(*textureIds))));
    if (!cache) {
      textures.back().ForceCache();
    }
    ++textureIds;
  }
}
#endif

void CCubeModel::SetStaticArraysCurrent() const {
  CGX_SET_ARRAY(GX_VA_CLR0, mInstance.GetColorPointer(),
                sizeof(CColor), mInstance.GetArrays().colors.size(), false);
  const void* unpacked = mInstance.GetTCPointer();
#if !RSTL_KYOTO_MATERIAL_RECORDS
  const void* packed = mInstance.GetPackedTCPointer();
  if (!packed) {
    if (IS_TARGET_PC && sUsingPackedLightmaps) {
      CCubeMaterial::ResetCachedMaterials();
    }
    sUsingPackedLightmaps = false;
  }

  if (sUsingPackedLightmaps) {
    CGX_SET_ARRAY(
        GX_VA_TEX0, packed,
        sizeof(ushort) * 2, mInstance.GetArrays().packedTexCoords.size(), TARGET_LITTLE_ENDIAN);
  } else {
    CGX_SET_ARRAY(GX_VA_TEX0, unpacked,
                  sizeof(CVector2f), mInstance.GetArrays().texCoords.size(), TARGET_LITTLE_ENDIAN);
  }

#endif
  if (unpacked) {
    for (int i = kFirstUnpackedTexCoord; i <= GX_VA_TEX7 - GX_VA_TEX0; ++i) {
      CGX_SET_ARRAY(static_cast< GXAttr >(i + GX_VA_TEX0), unpacked,
                    sizeof(CVector2f), mInstance.GetArrays().texCoords.size(), TARGET_LITTLE_ENDIAN);
    }
  }

  CCubeMaterial::KillCachedViewDepState();
}

void CCubeModel::SetArraysCurrent() const {
  CGX_SET_ARRAY(GX_VA_POS, mInstance.GetVertexPointer(),
                sizeof(CVector3f), mInstance.GetArrays().positions.size(), TARGET_LITTLE_ENDIAN);
  const int stride = (mFlags & kF_ShortNormals) ? sizeof(short) * 3 : sizeof(CVector3f);
  CGX_SET_ARRAY(GX_VA_NRM, mInstance.GetNormalPointer(),
                stride, mInstance.GetArrays().normals.size(), TARGET_LITTLE_ENDIAN);
  SetStaticArraysCurrent();
}

#if !RSTL_KYOTO_MATERIAL_RECORDS

void CCubeModel::SetSkinningArraysCurrent(TModelPositions positions, TModelNormals normals) const {
#if defined(TARGET_PC)
  const auto& arrays = mInstance.GetArrays();
  if (positions.empty()) {
    CGX_SET_ARRAY(GX_VA_POS, arrays.positions.data(), sizeof(CVector3f), arrays.positions.size(),
                  TARGET_LITTLE_ENDIAN);
  } else {
    CGX_SET_ARRAY(GX_VA_POS, positions.data(), sizeof(CVector3f), positions.size_bytes(),
                  TARGET_LITTLE_ENDIAN);
  }
  if (normals.empty()) {
    const int stride = (mFlags & kF_ShortNormals) ? sizeof(short) * 3 : sizeof(CVector3f);
    CGX_SET_ARRAY(GX_VA_NRM, arrays.normals.data(), stride, arrays.normals.size(),
                  TARGET_LITTLE_ENDIAN);
  } else {
    CGX_SET_ARRAY(GX_VA_NRM, normals.data(), sizeof(CVector3f), normals.size_bytes(),
                  TARGET_LITTLE_ENDIAN);
  }
#else
  CGraphics::sRenderState.SetVtxState(positions, normals,
                                      static_cast< const uint* >(mInstance.GetColorPointer()));
#endif
  SetStaticArraysCurrent();
}

void CCubeModel::SetUsingPackedLightmaps(const bool use) const {
  sUsingPackedLightmaps = use;
  if (sUsingPackedLightmaps) {
    CGX_SET_ARRAY(
        GX_VA_TEX0, mInstance.GetPackedTCPointer(),
        sizeof(ushort) * 2, mInstance.GetArrays().packedTexCoords.size(), TARGET_LITTLE_ENDIAN);
  } else {
    CGX_SET_ARRAY(GX_VA_TEX0, mInstance.GetTCPointer(),
                  sizeof(CVector2f), mInstance.GetArrays().texCoords.size(), TARGET_LITTLE_ENDIAN);
  }
}

#endif
#if RSTL_PRIME1
CCubeMaterial CCubeModel::GetMaterialByIndex(const int idx) const {
#if defined(TARGET_PC)
  return CCubeMaterial(GetModelMaterial(mInstance.GetMaterialData(), idx).data());
#else
  uint materialCount = 0;
  uint materialOffset = 0;
  const uchar* materialData =
      static_cast< const uchar* >(mInstance.GetMaterialPointer()) + (mTextures->size() + 1) * 4;
  materialCount = *reinterpret_cast< const uint* >(materialData++);
  materialCount = CBasics::SwapBytes(materialCount);
  materialData++;
  materialData++;
  materialData++;
  if (idx != 0) {
    materialOffset = GetMaterialOffset(materialData, idx);
  }

  materialData += (materialCount * 4);
  materialData += materialOffset;
  return CCubeMaterial(materialData);
#endif
}
#endif

void CCubeModel::DrawSurface(SurfaceArg surface, const CModelFlags& modelFlags) const {
  const MaterialRef material = GET_MATERIAL_FROM_SURFACE(surface);
  if (IF_RSTL_PRIME1_ELSE(material.IsFlagSet(kStateFlag_ShadowOccluderMesh) && !sDrawingOccluders,
                          MATERIAL_FLAGS(material) & sSkippedMaterialFlags)) {
    return;
  }

#if RSTL_KYOTO_MATERIAL_RECORDS
  CCubeMaterial::DrawMaterialSurface(modelFlags, surface, *this);
#else
  material.SetCurrent(modelFlags, surface, *this);
  CGX::CallDisplayList(surface.GetDisplayList(), surface.GetDisplayListSize());
#endif
}

#if !RSTL_PRIME1
void CCubeModel::DrawSurfaceFlat(SurfaceArg surface) const {
  const MaterialRef material = GetMaterial(surface);
  if (MATERIAL_FLAGS(material) & sSkippedMaterialFlags) {
    return;
  }
  CGX::SetVtxDescv_Compressed(material.GetVertexDesc());
  CGX::CallDisplayList(surface.GetDisplayList(), surface.GetDisplayListSize());
}
#endif

static inline const ushort proxy_to_uint(const uchar* data) {
  uchar bytes[2];
  bytes[0] = data[0];
  bytes[1] = data[1];
#ifdef __MWERKS__
  return CBasics::SwapBytes(*reinterpret_cast< const ushort* >(bytes));
#else
  ushort value;
  memcpy(&value, bytes, sizeof(value));
  return CBasics::SwapBytes(value);
#endif
}

#if RSTL_KYOTO_MATERIAL_RECORDS
#define WIREFRAME_VERTEX(vertex)                                                                   \
  if (sUseMatrixIndex) {                                                                           \
    CGX::MatrixIndex1u8(0);                                                                        \
  }                                                                                                \
  CGX::Position1x16(proxy_to_uint((vertex) + matrixIndexCount))
#else
#define WIREFRAME_VERTEX(vertex) CGX::Position1x16(proxy_to_uint(vertex))
#endif

void CCubeModel::DrawSurfaceWireframe(SurfaceArg surface) const {
  const MaterialRef material = GET_MATERIAL_FROM_SURFACE(surface);
#if RSTL_KYOTO_MATERIAL_RECORDS
  CGraphics::CAlphaContextGuard alphaGuard(0);
#endif
  uint vertexAttributes;
  static uint sLastDesc = 0;
  static uint sAttrCount = 0;
#if RSTL_KYOTO_MATERIAL_RECORDS
  static uint sMatrixIndexCount = 0;   // Guessed name
  static bool sUseMatrixIndex = false; // Guessed name
  CGraphics::EnableDestinationAlpha(0, 0);
#endif
  vertexAttributes = material.GetVertexDesc();

  if (vertexAttributes != sLastDesc) {
    sAttrCount = 0;
#if RSTL_KYOTO_MATERIAL_RECORDS
    sMatrixIndexCount = 0;
    sUseMatrixIndex = false;
    for (int i = GX_VA_POS; i <= GX_VA_TEX7; ++i) {
      if ((vertexAttributes >> ((i - GX_VA_POS) * 2)) & 3) {
        sAttrCount++;
      }
    }
    for (int i = 0; i < 8; ++i) {
      if ((vertexAttributes >> (i + 24)) & 1) {
        sMatrixIndexCount++;
      }
    }
#else
    for (int i = 0; i < 16; ++i) {
      if ((vertexAttributes >> (i * 2)) & 3) {
        sAttrCount++;
      }
    }
#endif
    sLastDesc = vertexAttributes;
  }

#if RSTL_KYOTO_MATERIAL_RECORDS
  const int matrixIndexCount = sMatrixIndexCount;
  const int vertexStride = sAttrCount * 2 + matrixIndexCount;
#else
  const int vertexStride = sAttrCount * 2;
#endif
  static const GXVtxDescList sDesc[] = {
      {GX_VA_POS, GX_INDEX16},
      {GX_VA_NULL, GX_NONE},
  };
#if RSTL_KYOTO_MATERIAL_RECORDS
  static const GXVtxDescList sMatrixDesc[] = {
      {GX_VA_PNMTXIDX, GX_DIRECT},
      {GX_VA_POS, GX_INDEX16},
      {GX_VA_NULL, GX_NONE},
  };
  CGX::SetVtxDescv(sUseMatrixIndex ? sMatrixDesc : sDesc);
#else
  CGX::SetVtxDescv(sDesc);
#endif
  CGX::SetTevDirect(GX_TEVSTAGE0);
  CGX::SetNumIndStages(0);
  CGX::SetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ONE);
  CGX::SetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
  CGX::SetNumChans(0);
#if IS_TARGET_PC
  // Wireframe vertices have only a position. Discard the previous material's texture inputs.
  CGX::SetNumTexGens(0);
  CGX::SetNumTevStages(1);
  CGX::SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
  CGX::SetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
  CGX::SetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
#else
  CGX::SetNumTexGens(1);
#endif
  CGX::SetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);

  if (!RSTL_PRIME1) {
    CGX::SetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
  }

  const int displayListSize = surface.GetDisplayListSize();
  const uchar* dispList = static_cast< const uchar* >(surface.GetDisplayList());
  for (int bytesRead = 0; bytesRead < displayListSize;) {
    const uchar pType = *dispList & 0xf8;
    if (!pType) {
      break;
    }
    bytesRead += 3;
    IF_RSTL_PRIME1_ELSE(ushort, int) elementCount = proxy_to_uint(dispList + 1);
    dispList += 3;
    if (elementCount < 3U) {
      break;
    }

    CGX::Begin(GX_LINESTRIP, GX_VTXFMT0, 4);
    WIREFRAME_VERTEX(dispList);
    WIREFRAME_VERTEX(dispList + vertexStride);
    WIREFRAME_VERTEX(dispList + vertexStride * 2);
    WIREFRAME_VERTEX(dispList);
    CGX::End();
    bytesRead += elementCount * vertexStride;
    dispList += vertexStride * 3;
    if (pType == GX_TRIANGLES) {
#if RSTL_PRIME1
      elementCount -= 3;
#else
      const ushort remaining = elementCount - 3;
#endif
      for (int j = 0; j < IF_RSTL_PRIME1_ELSE(elementCount, remaining); j += 3) {
        CGX::Begin(GX_LINESTRIP, GX_VTXFMT0, 4);
        WIREFRAME_VERTEX(dispList);
        WIREFRAME_VERTEX(dispList + vertexStride);
        WIREFRAME_VERTEX(dispList + vertexStride * 2);
        WIREFRAME_VERTEX(dispList);
        CGX::End();
        dispList += vertexStride * 3;
      }
    } else if (pType == GX_TRIANGLESTRIP) {
#if RSTL_PRIME1
      elementCount -= 3;
#else
      const ushort remaining = elementCount - 3;
#endif

      uint winding = 1;
      for (int j = 0; j < IF_RSTL_PRIME1_ELSE(elementCount, remaining); ++j) {
        CGX::Begin(GX_LINESTRIP, GX_VTXFMT0, 3);
        const uchar* last = dispList - vertexStride * ((winding ^ 1) + 1);
        const uchar* first = dispList - vertexStride * (winding + 1);
        WIREFRAME_VERTEX(first);
        WIREFRAME_VERTEX(dispList);
        WIREFRAME_VERTEX(last);
        CGX::End();
        dispList += vertexStride;
        winding ^= 1;
      }
    } else {
      if (pType != GX_TRIANGLEFAN) {
        break;
      }
#if RSTL_PRIME1
      elementCount -= 3;
#else
      const ushort remaining = elementCount - 3;
#endif

      const uchar* indices = dispList - vertexStride * 3;

      for (int j = 0; j < IF_RSTL_PRIME1_ELSE(elementCount, remaining); ++j) {
        const uchar* previous = dispList - vertexStride;
        CGX::Begin(GX_LINESTRIP, GX_VTXFMT0, 3);
        WIREFRAME_VERTEX(previous);
        WIREFRAME_VERTEX(dispList);
        WIREFRAME_VERTEX(indices);
        CGX::End();
        dispList += vertexStride;
      }
    }
  }
}

bool CCubeModel::TryLockTextures() const {
  if (!mLoadTextures) {
#if RSTL_KYOTO_MATERIAL_RECORDS
    CMaterialTextureState& textures = mTextureState;
    textures.LockTextures();
    if (textures.TryCacheTextures()) {
      mLoadTextures = true;
    }
#else
    bool texturesLoading = false;
    for (int i = 0; i < mTextures->size(); ++i) {
      (*mTextures)[i].Lock();
      if (!(*mTextures)[i].TryCache()) {

        texturesLoading = true;
      } else if (!(*mTextures)[i].GetObject()->LoadToMRAM()) {

        texturesLoading = true;
      }
    }

    if (!texturesLoading) {
      mLoadTextures = true;
    }
#endif
  }

  return !!mLoadTextures;
}

#if RSTL_KYOTO_MATERIAL_RECORDS

bool CCubeModel::AreRequestedTexturesLoaded() const {
  return mTextureState.HasLockedTextures() ? TryLockTextures() : false;
}
#endif

void CCubeModel::DrawSurfaces(const CModelFlags& flags) const {
  if (sDrawingWireframe) {
    for (CCubeSurface surface = GetNormalSurfaces(); surface.IsValid();
         surface = surface.GetNextSurface()) {
      DrawSurfaceWireframe(surface);
    }
    for (CCubeSurface surface = GetAlphaSurfaces(); surface.IsValid();
         surface = surface.GetNextSurface()) {
      DrawSurfaceWireframe(surface);
    }
  } else if ((flags.GetOtherFlags() & CModelFlags::kF_NoTextureLock) || TryLockTextures()) {
    for (CCubeSurface surface = GetNormalSurfaces(); surface.IsValid();
         surface = surface.GetNextSurface()) {
      DrawSurface(surface, flags);
    }
    for (CCubeSurface surface = GetAlphaSurfaces(); surface.IsValid();
         surface = surface.GetNextSurface()) {
      DrawSurface(surface, flags);
    }

#if RSTL_KYOTO_MATERIAL_RECORDS
    CCubeMaterial::EnsureTevsDirect();
#endif
  }
}

#if !RSTL_PRIME1
void CCubeModel::DrawSurfaces(u64 mask, const CModelFlags& flags) const {
  if (sDrawingWireframe) {
    for (CCubeSurface surface = GetNormalSurfaces(); surface.IsValid();
         surface = surface.GetNextSurface()) {
      DrawSurfaceWireframe(surface);
    }
    for (CCubeSurface surface = GetAlphaSurfaces(); surface.IsValid();
         surface = surface.GetNextSurface()) {
      DrawSurfaceWireframe(surface);
    }
  } else if ((flags.GetOtherFlags() & CModelFlags::kF_NoTextureLock) || TryLockTextures()) {
    for (CCubeSurface surface = GetNormalSurfaces(); surface.IsValid();
         surface = surface.GetNextSurface()) {
      if (GetMaterial(surface).GetMaterialMask() & mask) {
        DrawSurface(surface, flags);
      }
    }
    for (CCubeSurface surface = GetAlphaSurfaces(); surface.IsValid();
         surface = surface.GetNextSurface()) {
      if (GetMaterial(surface).GetMaterialMask() & mask) {
        DrawSurface(surface, flags);
      }
    }
  }
}
#endif

void CCubeModel::DrawNormalSurfaces(const CModelFlags& flags) const {
  if (sDrawingWireframe) {
    for (CCubeSurface surface = GetNormalSurfaces(); surface.IsValid();
         surface = surface.GetNextSurface()) {
      DrawSurfaceWireframe(surface);
    }
  } else if (TryLockTextures()) {
    for (CCubeSurface surface = GetNormalSurfaces(); surface.IsValid();
         surface = surface.GetNextSurface()) {
      DrawSurface(surface, flags);
    }

#if RSTL_KYOTO_MATERIAL_RECORDS
    CCubeMaterial::EnsureTevsDirect();
#endif
  }
}

void CCubeModel::DrawAlphaSurfaces(const CModelFlags& flags) const {
  if (sDrawingWireframe) {
    for (CCubeSurface surface = GetAlphaSurfaces(); surface.IsValid();
         surface = surface.GetNextSurface()) {
      DrawSurfaceWireframe(surface);
    }
  } else if (TryLockTextures()) {
    for (CCubeSurface surface = GetAlphaSurfaces(); surface.IsValid();
         surface = surface.GetNextSurface()) {
      DrawSurface(surface, flags);
    }

#if RSTL_KYOTO_MATERIAL_RECORDS
    CCubeMaterial::EnsureTevsDirect();
#endif
  }
}

#if RSTL_KYOTO_MATERIAL_RECORDS
#define FLAT_VERTEX_DESC(material) material.GetVertexDesc()
#else
#define FLAT_VERTEX_DESC(material) material.GetVertexDescLwzx()
#endif

#if RSTL_PRIME1
void CCubeModel::DrawFlat(TModelPositions positions, TModelNormals normals,
                          ESurfaceSelection which) const
#else
void CCubeModel::DrawFlat(int which) const
#endif
{
#if RSTL_PRIME1
  if (IF_TARGET_PC_OR(true, positions != nullptr)) {
    SetSkinningArraysCurrent(positions, normals);
  } else {
    SetArraysCurrent();
  }
#else
  SetArraysCurrent();
#endif
  if (which != kSS_Sorted) {
    for (CCubeSurface surface = mFirstUnsorted; surface.IsValid();
         surface = surface.GetNextSurface()) {
      const MaterialRef material = GET_MATERIAL_FROM_SURFACE(surface);
      CGX::SetVtxDescv_Compressed(FLAT_VERTEX_DESC(material));
      CGX::CallDisplayList(surface.GetDisplayList(), surface.GetDisplayListSize());
    }
  }

  if (which != kSS_Unsorted) {
    for (CCubeSurface surface = mFirstSorted; surface.IsValid();
         surface = surface.GetNextSurface()) {
      const MaterialRef material = GET_MATERIAL_FROM_SURFACE(surface);
      CGX::SetVtxDescv_Compressed(FLAT_VERTEX_DESC(material));
      CGX::CallDisplayList(surface.GetDisplayList(), surface.GetDisplayListSize());
    }
  }
}

void CCubeModel::Draw(const CModelFlags& flags) const {
  CCubeMaterial::KillCachedViewDepState();
  SetArraysCurrent();
  DrawSurfaces(flags);
}

#if RSTL_PRIME1
void CCubeModel::Draw(TModelPositions positions, TModelNormals normals,
                      const CModelFlags& flags) const
#else
void CCubeModel::Draw(u64 mask, const CModelFlags& flags) const
#endif
{

  CCubeMaterial::KillCachedViewDepState();
#if RSTL_PRIME1
  SetSkinningArraysCurrent(positions, normals);
  DrawSurfaces(flags);
#else
  SetArraysCurrent();
  DrawSurfaces(mask, flags);
#endif
}

void CCubeModel::DrawNormal(const CModelFlags& flags) const {
  CCubeMaterial::KillCachedViewDepState();
  SetArraysCurrent();
  DrawNormalSurfaces(flags);
}

void CCubeModel::DrawAlpha(const CModelFlags& flags) const {
  CCubeMaterial::KillCachedViewDepState();
  SetArraysCurrent();
  DrawAlphaSurfaces(flags);
}

void CCubeModel::SetDrawingOccluders(const bool drawOccluders) {
#if RSTL_PRIME1
  sDrawingOccluders = drawOccluders;
#else
  if (drawOccluders) {
    sSkippedMaterialFlags &= ~OCCLUDER_FLAG;
  } else {
    sSkippedMaterialFlags |= OCCLUDER_FLAG;
  }
#endif
}

#if !RSTL_KYOTO_MATERIAL_RECORDS
void CCubeModel::SetModelWireframe(const bool drawWireframe) { sDrawingWireframe = drawWireframe; }

void CCubeModel::UnlockTextures() const {
  for (rstl::vector< TCachedToken< CTexture > >::iterator texture = mTextures->begin();
       texture != mTextures->end(); ++texture) {

    texture->Unlock();
  }

  mLoadTextures = false;
}

void CCubeModel::RemapMaterialData(TModelData data,
                                   rstl::vector< TCachedToken< CTexture > >* texture) {
  mInstance.SetMaterialPointer(data);
  mTextures = texture;
  mLoadTextures = false;
#if !RSTL_PRIME1
  CacheMaterialData();
#endif
}
#endif

void CCubeModel::DrawNormal(IF_RSTL_PRIME1(TModelPositions positions, TModelNormals normals, )
                                ESurfaceSelection which) const {
  CGX::SetNumIndStages(0);
  CGX::SetNumTevStages(1);
  CGX::SetNumTexGens(1);
  CGX::SetZMode(true, GX_LEQUAL, true);
  CGX::SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
  CGX::SetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO);
  CGX::SetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
  CGX::SetStandardTevColorAlphaOp(GX_TEVSTAGE0);
  CGX::SetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_ONE, GX_LO_CLEAR);
#if RSTL_PRIME1
  DrawFlat(positions, normals, which);
#else
  CGX::SetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
  DrawFlat(which);
#endif
}

#if !RSTL_PRIME1
#if !RSTL_KYOTO_MATERIAL_RECORDS
void CCubeModel::CacheMaterialData() {
  const uint* data = static_cast< const uint* >(mInstance.GetMaterialPointer());
  data += mTextures->size() + 1;
  const uint materialCount = CBasics::SwapBytes(*data++);
  mMaterialOffsets = data;
  data += materialCount;
  mMaterialData = reinterpret_cast< const uchar* >(data);
}
#endif
#endif
