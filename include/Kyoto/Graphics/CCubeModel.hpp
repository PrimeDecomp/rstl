#ifndef _CCUBEMODEL
#define _CCUBEMODEL
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "rstl/types.h"
#include "Kyoto/Graphics/CCubeSurface.hpp"
#include "Kyoto/Graphics/CCubeMaterial.hpp"
#if RSTL_KYOTO_MATERIAL_RECORDS
#include "Kyoto/Graphics/CMaterialTextureState.hpp"
#endif
#include "Kyoto/Graphics/ModelTypes.hpp"

#include "Kyoto/Math/CAABox.hpp"
#include "Kyoto/TToken.hpp"
#include "rstl/vector.hpp"

class CCubeSurface;
class CModelFlags;
class CSimplePool;
class CStopwatch;
class CTexture;
class CTransform4f;
class CVector3f;
class IObjectStore;

enum ESurfaceSelection {
  kSS_Unsorted,
  kSS_Sorted,
  kSS_All,
};

class CCubeModel {
public:
  // Guessed names.
  enum EFlagBits {
    kFB_HiddenInCombatVisor = 1,
    kFB_HiddenInThermalVisor = 2,
    kFB_HiddenInDarkVisor = 2,
    kFB_HiddenInXRayVisor = 3,
  };

  enum EFlags {
    kF_ShortNormals = 0x01,
    kF_HiddenInCombatVisor = 0x02,
    kF_HiddenInThermalVisor = 0x04,
    kF_HiddenInXRayVisor = 0x08,
    kF_ThermalHotAreaPass = 0x10,
    kF_ThermalHotUnsortedPass = 0x20,
  };

#if RSTL_PRIME1 || RSTL_KYOTO_MATERIAL_RECORDS
  typedef void* SurfaceListType;
#else
  typedef CCubeSurface SurfaceListType;
#endif
  typedef rstl::vector< SurfaceListType > SurfaceList;

  class ModelInstance {
  public:
#if defined(TARGET_PC)
    ModelInstance(TModelData materialData, const SModelArrays& arrays)
    : mMaterialData(materialData), mArrays(arrays) {}
#else
    ModelInstance(SurfaceList& surfaces, TModelData materialData, const void* positions,
                  const void* normals, const void* colors, const void* uvs
#if !RSTL_KYOTO_MATERIAL_RECORDS
                  ,
                  const void* packedTexCoords
#endif
                  )
    : mSurfacePtrs(surfaces)
    , mMaterialData(materialData)
    , mPositions(positions)
    , mNormals(normals)
    , mColors(colors)
    , mTexCoords(uvs)
#if !RSTL_KYOTO_MATERIAL_RECORDS
    , mPackedTexCoords(packedTexCoords)
#endif
    {
    }

    SurfaceList& Surfaces() { return mSurfacePtrs; }
    const SurfaceList& Surfaces() const { return mSurfacePtrs; }
    const SurfaceList& GetSurfaces() const { return mSurfacePtrs; }
#endif

    const void* GetMaterialPointer() const { return GetModelDataPointer(mMaterialData); }
    TModelData GetMaterialData() const { return mMaterialData; }
    void SetMaterialPointer(TModelData mat) { mMaterialData = mat; }
#if defined(TARGET_PC)
    const SModelArrays& GetArrays() const { return mArrays; }
    const void* GetVertexPointer() const { return mArrays.positions.data(); }
    const void* GetNormalPointer() const { return mArrays.normals.data(); }
    const void* GetColorPointer() const { return mArrays.colors.data(); }
    const void* GetTCPointer() const { return mArrays.texCoords.data(); }
    const void* GetPackedTCPointer() const { return mArrays.packedTexCoords.data(); }
#else
    const void* GetVertexPointer() const { return mPositions; }
    const void* GetNormalPointer() const { return mNormals; }
    const void* GetColorPointer() const { return mColors; }
    const void* GetTCPointer() const { return mTexCoords; }
#if !RSTL_KYOTO_MATERIAL_RECORDS
    const void* GetPackedTCPointer() const { return mPackedTexCoords; }
#endif
#endif

  private:
#if !defined(TARGET_PC)
    SurfaceList& mSurfacePtrs;
#endif
    TModelData mMaterialData;
#if defined(TARGET_PC)
    SModelArrays mArrays;
#else
    const void* mPositions;
    const void* mNormals;
    const void* mColors;
    const void* mTexCoords;
#if !RSTL_KYOTO_MATERIAL_RECORDS
    const void* mPackedTexCoords;
#endif
#endif
  };

#if defined(TARGET_PC)
  CCubeModel(std::span< const TModelData > surfaces,
             rstl::vector< TCachedToken< CTexture > >* textures, TModelData materialData,
             const SModelArrays& arrays, const CAABox& bounds, uchar flags, bool texturesLoaded,
             uint idx);
#elif RSTL_KYOTO_MATERIAL_RECORDS
  CCubeModel(CSimplePool* pool, SurfaceList* surfaces, TModelData materialData,
             const void* positions, const void* normals, const void* colors, const void* uvs,
             const CAABox& bounds, uchar flags, bool texturesLoaded, uint idx);
#else
  CCubeModel(SurfaceList* surfaces, rstl::vector< TCachedToken< CTexture > >* textures,
             TModelData materialData, const void* positions, const void* normals,
             const void* colors, const void* uvs, const void* compressedUvs, const CAABox& bounds,
             uchar flags, bool texturesLoaded, uint idx);
#endif

  static void SetRenderModelBlack(bool v);
#if RSTL_KYOTO_MATERIAL_RECORDS
  static void SetModelWireframe(bool v) { sDrawingWireframe = v; }
  static bool IsDrawingWireframe() { return sDrawingWireframe; } // Guessed name
#else
  static void SetModelWireframe(bool v);
#endif
  static void DisableShadowMaps();
  static void EnableShadowMaps(const CTexture*, const CTransform4f&, unsigned char, unsigned char);
  static void SetNewPlayerPositionAndTime(const CVector3f& pos, const CStopwatch& stopwatch);
  static void SetDrawingOccluders(bool);
#if !RSTL_KYOTO_MATERIAL_RECORDS
  static void MakeTexturesFromMats(TModelData data,
                                   rstl::vector< TCachedToken< CTexture > >& textures,
                                   IObjectStore& store, bool cache);

  void UnlockTextures() const;
#endif
  bool TryLockTextures() const;
#if RSTL_KYOTO_MATERIAL_RECORDS
  bool AreRequestedTexturesLoaded() const; // Guessed name
#else
  void RemapMaterialData(TModelData data, rstl::vector< TCachedToken< CTexture > >* textures);
#endif
  void SetStaticArraysCurrent() const;
  void SetArraysCurrent() const;
#if !RSTL_KYOTO_MATERIAL_RECORDS
  void SetSkinningArraysCurrent(TModelPositions positions, TModelNormals normals) const;
#endif
  void SetUsingPackedLightmaps(bool v) const;
  static bool IsUsingPackedLightmaps() { return sUsingPackedLightmaps; }

  void Draw(const CModelFlags& flags) const;
  void Draw(u64 mask, const CModelFlags& flags) const;
#if !RSTL_KYOTO_MATERIAL_RECORDS
  void Draw(TModelPositions positions, TModelNormals normals, const CModelFlags& flags) const;
#endif
  void DrawNormal(const CModelFlags& flags) const;
  void DrawNormal(ESurfaceSelection which) const;
#if !RSTL_KYOTO_MATERIAL_RECORDS
  void DrawNormal(TModelPositions positions, TModelNormals normals, ESurfaceSelection which) const;
#endif
  void DrawAlpha(const CModelFlags& flags) const;
  void DrawFlat(int flags) const;
#if !RSTL_KYOTO_MATERIAL_RECORDS
  void DrawFlat(TModelPositions positions, TModelNormals normals, ESurfaceSelection which) const;
#endif
#if RSTL_KYOTO_MATERIAL_RECORDS
  void DrawSurface(CCubeSurface surface, const CModelFlags& flags) const;
  void DrawSurfaceWireframe(CCubeSurface surface) const;
  void DrawSurfaceFlat(CCubeSurface surface) const; // Guessed name.
#else
  void DrawSurface(const CCubeSurface& surface, const CModelFlags& flags) const;
  void DrawSurfaceWireframe(const CCubeSurface& surface) const;
  void DrawSurfaceFlat(const CCubeSurface& surface) const; // Guessed name.
#endif
  void DrawSurfaces(const CModelFlags& flags) const;
  void DrawSurfaces(u64 mask, const CModelFlags& flags) const;
  void DrawNormalSurfaces(const CModelFlags& flags) const;
  void DrawAlphaSurfaces(const CModelFlags& flags) const;

  const ModelInstance& GetModelInstance() const { return mInstance; }
  const void* GetPositions() const { return mInstance.GetVertexPointer(); }
  const void* GetNormals() const { return mInstance.GetNormalPointer(); }
  bool AreTexturesLoaded() const { return !mLoadTextures; }
  uchar GetModelFlags() const { return mFlags; }
  int GetModelIndex() const { return mIdx; }
  const CAABox& GetBoundingBox() const { return mBounds; }
  const CCubeSurface& GetNormalSurfaces() const { return mFirstUnsorted; }
  const CCubeSurface& GetAlphaSurfaces() const { return mFirstSorted; }
  bool GetShouldDrawWorldFlag() const { return mVisible; }
  void SetShouldDrawWorldFlag(bool shouldDraw) { mVisible = shouldDraw; }

#if RSTL_KYOTO_MATERIAL_RECORDS
  const rstl::vector< TCachedToken< CTexture > >& GetTextures() const {
    return mTextureState.GetTextures();
  }
  CMaterialTextureState& GetTextureState() const { return mTextureState; } // Guessed name

  const CMaterialDataFactory::SMaterial& GetMaterial(CCubeSurface surface) const {
    return GetMaterialByIndex(surface.GetMaterialIndex());
  }

  const CMaterialDataFactory::SMaterial& GetMaterialByIndex(int index) const {
    return mMaterials[index];
  }
#else
  const rstl::vector< TCachedToken< CTexture > >* GetTexturesPtr() const { return mTextures; }

  CCubeMaterial GetMaterialByIndex(int index) const;
  const rstl::vector< TCachedToken< CTexture > >& GetTextures() const { return *mTextures; }
  // Guessed name; the target passes a surface handle by value for material lookup.
  CCubeMaterial GetMaterial(CCubeSurface surface) const {
    return GetMaterialByIndex(surface.GetMaterialIndex());
  }
#endif

#if defined(TARGET_PC)
  int GetSurfaceCount() const { return mSurfaces.size(); }
  CCubeSurface GetSurface(int index) const { return CCubeSurface(&mSurfaces[index]); }
  size_t GetSurfaceStorageSize() const {
    return mSurfaces.capacity() * sizeof(CCubeSurface::SSurfaceData);
  }
#else
  int GetSurfaceCount() const { return mInstance.Surfaces().size(); }
  CCubeSurface GetSurface(int index) const { return CCubeSurface(mInstance.Surfaces()[index]); }
#endif

private:
#if !RSTL_KYOTO_MATERIAL_RECORDS
  void CacheMaterialData(); // Guessed name; caches the offsets and material payload.

#endif
  ModelInstance mInstance;
#if RSTL_KYOTO_MATERIAL_RECORDS
  rstl::vector< CMaterialDataFactory::SMaterial > mMaterials;
  mutable CMaterialTextureState mTextureState;
#else
  rstl::vector< TCachedToken< CTexture > >* mTextures;
#endif
  CAABox mBounds;
  CCubeSurface mFirstUnsorted;
  CCubeSurface mFirstSorted;
  mutable bool mLoadTextures : 1;
  bool mVisible : 1;
#if !RSTL_PRIME1
  uchar x40_ : 6;
#endif

  uchar mFlags; // EFlags
  int mIdx;
#if !RSTL_PRIME1 && !RSTL_KYOTO_MATERIAL_RECORDS
  const uint* mMaterialOffsets;
  const uchar* mMaterialData;
#endif
#if defined(TARGET_PC)
  rstl::vector< CCubeSurface::SSurfaceData > mSurfaces;
#endif

  static bool sUsingPackedLightmaps;
#if RSTL_KYOTO_MATERIAL_RECORDS
  static bool sDrawingWireframe;
#endif
};
#if !RSTL_PRIME1
CHECK_SIZEOF(CCubeModel, RSTL_KYOTO_MATERIAL_RECORDS ? 0x78 : 0x50)
#endif

#if !RSTL_PRIME1 && !RSTL_KYOTO_MATERIAL_RECORDS
inline CCubeMaterial CCubeModel::GetMaterialByIndex(int index) const {
  // FIXME: needs a special variant for PC?
  const uint offset = index != 0 ? CBasics::SwapBytes(mMaterialOffsets[index - 1]) : 0;
  return CCubeMaterial(mMaterialData + offset);
}
#endif

#endif // _CCUBEMODEL
