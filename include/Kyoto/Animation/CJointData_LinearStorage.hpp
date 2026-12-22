#ifndef _CJOINTDATA_LINEARSTORAGE
#define _CJOINTDATA_LINEARSTORAGE

#include "rstl/static_assert.hpp"
#include "rstl/types.h"

#include "Kyoto/Math/CQuaternion.hpp"
#include "Kyoto/Math/CVector3f.hpp"

class CCharLayoutInfo;
class CJointPoseCursor;

// Guessed name. A strided cursor into the joint pose arrays.
union UJointCursor {
  UJointCursor(uchar* bytes) : mBytes(bytes) {}

  uchar* mBytes;
  CQuaternion* mRotation;
  CVector3f* mVector;
};

class CJointData_LinearStorage {
public:
  enum EAllocateFrom {
    kAF_Pool, // Guessed name: falls back to heap allocation when the pool is exhausted.
    kAF_Heap, // Guessed name.
  };

  CJointData_LinearStorage(int count, EAllocateFrom allocateFrom);
  ~CJointData_LinearStorage();
  void SetZeroRotation();
  void SetReferenceOffsets(const CCharLayoutInfo& layout);
  // Guessed names; the native operations preserve the existing flags and use this count.
  void Add(const CJointData_LinearStorage& other, float weight);
  void Blend(const CJointData_LinearStorage& other, float weight);
  // Guessed name; clears flags without modifying the stored pose.
  void ResetFlags();
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  void ResetTransforms(); // Guessed name.
#endif

  UJointCursor GetRotations() { return mRotations; }
  const uchar* GetRotations() const { return mRotations.mBytes; }

  UJointCursor GetTranslations() { return mTranslations; }
  const uchar* GetTranslations() const { return mTranslations.mBytes; }

  UJointCursor GetScales() { return mScales; }
  const uchar* GetScales() const { return mScales.mBytes; }
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  int GetNumJoints() const { return mCount; }
#endif

  int GetStride() const { return mStride; }

  CQuaternion& Rotation(int index) {
    return *reinterpret_cast< CQuaternion* >(mRotations.mBytes + mStride * index);
  }

  const CQuaternion& Rotation(int index) const {
    return *reinterpret_cast< const CQuaternion* >(mRotations.mBytes + mStride * index);
  }

  CVector3f& Translation(int index) {
    return *reinterpret_cast< CVector3f* >(mTranslations.mBytes + mStride * index);
  }

  const CVector3f& Translation(int index) const {
    return *reinterpret_cast< const CVector3f* >(mTranslations.mBytes + mStride * index);
  }

  CVector3f& Scale(int index) {
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
    return *reinterpret_cast< CVector3f* >(mScales.mBytes + index * mStride);
#else
    return *reinterpret_cast< CVector3f* >(mScales.mBytes + mStride * index);
#endif
  }

  const CVector3f& Scale(int index) const {
    return *reinterpret_cast< const CVector3f* >(mScales.mBytes + index * mStride);
  }

  bool HasScales() const { return mHasScales; }

  bool UsesZeroOffsets() const { return mUseZeroOffsets; }
  void SetUseZeroOffsets(bool value) { mUseZeroOffsets = value; }

  void SetHasOffsets(bool value) { mHasOffsets = value; }

  void SetHasScales(bool value) { mHasScales = value; }

  void ResetScales(); // Guessed name.

private:
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  friend class CJointPoseCursor;
#endif

  // Guessed name; may change the selected allocation policy on pool exhaustion.
  static void* Allocate(int count, EAllocateFrom requested, EAllocateFrom& selected);

  EAllocateFrom mAllocationType;
  void* mStorage;
  int mCount;
  bool mHasScales : 1;
  bool mHasOffsets : 1;
  bool mUseZeroOffsets : 1;
  UJointCursor mRotations;
  UJointCursor mTranslations;
  UJointCursor mScales;
  int mStride;
};
CHECK_SIZEOF(CJointData_LinearStorage, 0x20)

#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
// Guessed names. Walks the joint pose arrays, which share one stride.
class CJointPoseCursor {
public:
  explicit CJointPoseCursor(const CJointData_LinearStorage& data)
  : mData(data)
  , mRotations(data.GetRotations())
  , mTranslations(data.GetTranslations())
  , mScales(data.GetScales())
  , mStride(data.mStride) {}

  const CQuaternion& GetRotation() const {
    return *reinterpret_cast< const CQuaternion* >(mRotations);
  }
  const CVector3f& GetTranslation() const {
    return *reinterpret_cast< const CVector3f* >(mTranslations);
  }
  const CVector3f& GetScale() const { return *reinterpret_cast< const CVector3f* >(mScales); }

  // Reads the scale of any joint, wherever the cursor is.
  const CVector3f& GetJointScale(int index) const {
    return *reinterpret_cast< const CVector3f* >(mData.GetScales() + mStride * index);
  }

  void NextRotation() { mRotations += mStride; }
  void NextTranslation() { mTranslations += mStride; }
  void NextScale() { mScales += mStride; }

private:
  const CJointData_LinearStorage& mData;
  const uchar* mRotations;
  const uchar* mTranslations;
  const uchar* mScales;
  int mStride;
};
#endif

#endif // _CJOINTDATA_LINEARSTORAGE
