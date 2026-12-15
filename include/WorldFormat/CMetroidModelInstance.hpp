#ifndef _CMETROIDMODELINSTANCE
#define _CMETROIDMODELINSTANCE

#include "rstl/RstlVersions.h"

#include "Kyoto/Graphics/CCubeMaterial.hpp"
#include "Kyoto/Graphics/CCubeSurface.hpp"
#include "Kyoto/Graphics/ModelTypes.hpp"
#include "Kyoto/Math/CAABox.hpp"
#include "Kyoto/Math/CTransform4f.hpp"
#include "rstl/static_assert.hpp"
#include "rstl/vector.hpp"

#if defined(TARGET_PC)
#include "Metaforce/Game/CModelSectionReader.hpp"
#include <vector>
#endif

class CMetroidModelInstance {
public:
#if RSTL_PRIME1
  typedef void* TSurface;
#else
  typedef CCubeSurface TSurface;
#endif

#if !RSTL_PRIME1
  // Reconstructed name for the borrowed serialized group-count/index table.
  class CSurfaceGroups {
  public:
    explicit CSurfaceGroups(const void* data) : mData(static_cast< const ushort* >(data)) {}
    ushort GetSurfaceCount(int group) const;
    const ushort* GetSurfaceIndices(int group) const;

  private:
    const ushort* mData;
  };

  // Guessed names. Each serialized surface record is two halfwords after the header.
  class CSurfaceRecords {
  public:
    explicit CSurfaceRecords(const void* data) : mData(static_cast< const ushort* >(data)) {}
    const ushort* GetData() const { return mData; }
    const ushort GetAreaIndex(int surface) const { return mData[surface * 2 + 2]; }

  private:
    const ushort* mData;
  };
#endif

#if defined(TARGET_PC)
  CMetroidModelInstance(TModelData header, TModelData materialData, const SModelArrays& arrays,
                        const std::vector< TModelData >& surfaces IF_NOT_RSTL_PRIME1(
                            , std::span< uchar > section1, std::span< uchar > section2));
#else
  CMetroidModelInstance(const void* header, const void* materials, const void* positions,
                        const void* normals, const void* colors, const void* texCoords,
                        const void* packedTexCoords,
                        const rstl::vector< TSurface >& surfaces IF_NOT_RSTL_PRIME1(
                            , const void* const& section1, const void* const& section2));
#endif
  IF_RSTL_PRIME1(~CMetroidModelInstance() {})

  TModelData GetMaterialData() const { return mMaterialData; }
  const void* GetMaterialPointer() const { return GetModelDataPointer(mMaterialData); }
#if defined(TARGET_PC)
  const std::vector< TModelData >& GetSurfaces() const { return mSurfaces; }
  CCubeSurface GetSurface(int index) const { return CCubeSurface(&mSurfaceHeaders[index]); }
  const SModelArrays& GetArrays() const { return mArrays; }
  const void* GetVertexPointer() const { return mArrays.positions.data(); }
  const void* GetNormalPointer() const { return mArrays.normals.data(); }
  const void* GetColorPointer() const { return mArrays.colors.data(); }
  const void* GetTCPointer() const { return mArrays.texCoords.data(); }
  const void* GetPackedTCPointer() const { return mArrays.packedTexCoords.data(); }
#else
  const rstl::vector< TSurface >& GetSurfaces() const { return mSurfaces; }
  CCubeSurface GetSurface(int index) const { return CCubeSurface(mSurfaces[index]); }
  const void* GetVertexPointer() const { return mPositions; }
  const void* GetNormalPointer() const { return mNormals; }
  const void* GetColorPointer() const { return mColors; }
  const void* GetTCPointer() const { return mTexCoords; }
  const void* GetPackedTCPointer() const { return mPackedTexCoords; }
#endif

  const CAABox& GetBoundingBox() const { return mWorldBounds; }
  int GetFlags() const { return mFlags; }
#if !RSTL_PRIME1
  CSurfaceGroups GetSurfaceGroups() const { return CSurfaceGroups(mSurfaceGroups); }

  // Guessed name. Each serialized surface record is two halfwords after the header.
  ushort GetSurfaceAreaIndex(int surface) const {
    return static_cast< const ushort* >(x74_)[surface * 2 + 2];
  }
  CSurfaceRecords GetSurfaceRecords() const { return CSurfaceRecords(x74_); } // Guessed name

  // Guessed names. The resource stores cumulative surface counts followed by indices.
  ushort GetSurfaceCountInGroup(int group) const {
    const ushort* table = static_cast< const ushort* >(mSurfaceGroups);
    return group == 0 ? table[group + 1] : table[group + 1] - table[group];
  }
  const ushort* GetSurfaceIndices(int group) const {
    const ushort* table = static_cast< const ushort* >(mSurfaceGroups);
    const ushort start = group == 0 ? 0 : table[group];
    return table + table[0] + 1 + start;
  }

  // Guessed name. The material section starts with the texture count and texture IDs; surface
  // loops read the count once per model and pass it to GetMaterialByIndex.
  uint GetTextureCount() const {
    return CBasics::SwapBytes(*static_cast< const uint* >(GetMaterialPointer()));
  }
  // Guessed name.
  struct SMaterialCursor {
    const uchar* mData;
  };

  CCubeMaterial GetMaterialByIndex(uint textureCount, uint index) const {
    SMaterialCursor cursor;
    cursor.mData = static_cast< const uchar* >(GetMaterialPointer());
    cursor.mData += (textureCount + 1) * sizeof(uint);
    const uint count = CBasics::SwapBytes(*reinterpret_cast< const uint* >(cursor.mData));
    cursor.mData += sizeof(uint);
    uint offset = 0;
    if (index != 0) {
      offset = CBasics::SwapBytes(reinterpret_cast< const uint* >(cursor.mData)[index - 1]);
    }
    cursor.mData += count * sizeof(uint);
    cursor.mData += offset;
    return CCubeMaterial(cursor.mData);
  }

  CCubeMaterial GetMaterialByIndex(uint index) const {
    const uint* data = static_cast< const uint* >(GetMaterialPointer());
    const uint* offsets = data + CBasics::SwapBytes(data[0]) + 1;
    const uint count = CBasics::SwapBytes(offsets[0]);
    const uint* table = offsets + 1;
    uint offset = 0;
    if (index != 0) {
      offset = CBasics::SwapBytes(table[index - 1]);
    }
    return CCubeMaterial(reinterpret_cast< const uchar* >(table + count) + offset);
  }
#endif

private:
  int mFlags; // CCubeModel::EFlags
  CTransform4f mWorldTransform;
  CAABox mWorldBounds;
  TModelData mMaterialData;
#if defined(TARGET_PC)
  std::vector< TModelData > mSurfaces;
  std::vector< CCubeSurface::SSurfaceData > mSurfaceHeaders;
  SModelArrays mArrays;
#else
  rstl::vector< TSurface > mSurfaces;
  const void* mPositions;
  const void* mNormals;
  const void* mColors;
  const void* mTexCoords;
  const void* mPackedTexCoords;
#endif
#if !RSTL_PRIME1
  const void* x74_;
  const void* mSurfaceGroups; // Guessed name.
#endif
};
#if RSTL_PRIME1
CHECK_SIZEOF(CMetroidModelInstance, 0x74)
#else
CHECK_SIZEOF(CMetroidModelInstance, 0x7c)
NESTED_CHECK_SIZEOF(CMetroidModelInstance, CSurfaceGroups, 4)
#endif

#endif // _CMETROIDMODELINSTANCE
