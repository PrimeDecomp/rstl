#ifndef _CPOINODE
#define _CPOINODE
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "rstl/types.h"

#include "Kyoto/Animation/CCharAnimTime.hpp"
#include "Kyoto/Animation/CPOIFilter.hpp"
#include "Kyoto/Animation/CSegId.hpp"
#if RSTL_RETAIL_CORRUPTION
#include "Kyoto/Math/CVector3f.hpp"
#endif
#include "rstl/string.hpp"
#include "rstl/vector.hpp"

class CInputStream;

enum EPOIType {
  kPT_Loop = 0,
  kPT_EmptyBool = 1,
  kPT_EmptyInt32 = 2,
  kPT_SoundInt32 = 4,
  kPT_Particle = 5,
  kPT_UserEvent = 6,
  kPT_RandRate = 7,
  kPT_Sound = 8,
  kPT_StopLoopedSound = 9 // Guessed name
};

class CPOINode {
public:
  // Guessed names. Sound nodes above skExtendedVersion carry segment and pitch fields;
  // skInvalidNameHash marks unused POI state slots.
  static const uint skInvalidNameHash;
  static const ushort skExtendedVersion;
  static const int skDefaultUnk2C;
  CPOINode(TPOINameParam name, const EPOIType type, const CCharAnimTime& time,
#if RSTL_RETAIL_CORRUPTION
           int duration,
#endif
           const int index,
           const bool unique, const float weight, const int charIdx, const int flags
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
           ,
           const int unk2C = skDefaultUnk2C, const CSegId& segId = CSegId()
#endif
#if RSTL_RETAIL_CORRUPTION
           , const CVector3f& offset = CVector3f::Zero()
#endif
  );
  CPOINode(CInputStream& in);
  virtual ~CPOINode() {}

  TPOINameParam GetStoredName() const { return mName; } // Guessed name
#if RSTL_PRIME1
  const rstl::string& GetString() const { return mName; }
#else
  uint GetNameHash() const { return mName; }
#endif

  const EPOIType GetPoiType() const { return static_cast< EPOIType >(mType); }
  const CCharAnimTime& GetTime() const { return mTime; }
  void SetTime(const CCharAnimTime& time) { mTime = time; }
#if RSTL_RETAIL_CORRUPTION
  void SetTimeOffset(float seconds) { x44_ = seconds; } // Guessed name
  int GetDuration() const { return mDuration; }         // Guessed name
  const CVector3f& GetOffset() const { return mOffset; } // Guessed name
#endif
  const int GetIndex() const { return mIndex; }
  const bool GetSaveState() const { return mUnique; }
  const float GetWeight() const { return mWeight; }
  const int GetCharacterIndex() const { return mCharIdx; }
  const int GetFlags() const { return mFlags; }

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  const int GetUnk2C() const { return mUnk2C; }
  const CSegId& GetSegId() const { return mSegId; }
#endif
  bool operator>(const CPOINode& other) const;
  bool operator<(const CPOINode& other) const;

  static int compare(const void* a, const void* b);
  static uint GetHashForString(const char* str);

protected:
  ushort mVersion;
  TStoredPOIName mName;
  ushort mType;
  CCharAnimTime mTime;
#if RSTL_RETAIL_CORRUPTION
  int mDuration; // Guessed name
#endif
  int mIndex;
  bool mUnique;
  float mWeight;
  int mCharIdx;
  int mFlags;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  int mUnk2C;
  CSegId mSegId; // Guessed name
#endif
#if RSTL_RETAIL_CORRUPTION
  CVector3f mOffset; // Guessed name
  float x44_;
#endif
};

#if !RSTL_PRIME1
inline bool CPOINode::operator>(const CPOINode& other) const { return mTime > other.mTime; }

inline bool CPOINode::operator<(const CPOINode& other) const { return mTime < other.mTime; }
#endif
DECLARE_FULL_SIZE_FOR(CPOINode, RSTL_RETAIL_CORRUPTION ? 0x48
                                : RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x34
                                : RSTL_PRIME1 ? 0x38 : 0x2c)
CHECK_SIZEOF(CPOINode, CPOINode_FULL_SIZE)

#endif // _CPOINODE
