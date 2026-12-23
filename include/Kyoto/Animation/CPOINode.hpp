#ifndef _CPOINODE
#define _CPOINODE
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "rstl/types.h"

#include "Kyoto/Animation/CCharAnimTime.hpp"
#include "rstl/string.hpp"
#include "rstl/vector.hpp"
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "Kyoto/Animation/CSegId.hpp"
#endif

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

// Echoes replaces Prime's node name string with a CRC32 hash of it.
class CPOINode {
public:
#if !RSTL_PRIME1
  // Guessed names. Sound nodes above skExtendedVersion carry segment and pitch fields;
  // skInvalidNameHash marks unused POI state slots.
  static const uint skInvalidNameHash;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  static const int skDefaultUnk2C;
#else
  static const ushort skExtendedVersion;
#endif
#endif
  CPOINode(
#if RSTL_PRIME1
      const rstl::string& name, EPOIType type,
#else
      const uint nameHash, const EPOIType type,
#endif
      const CCharAnimTime& time, const int index, const bool unique, const float weight,
      const int charIdx, const int flags
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
      ,
      const int unk2C = skDefaultUnk2C, const CSegId& segId = CSegId()
#endif
  );
  CPOINode(CInputStream& in);
  virtual ~CPOINode() {}

// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
  const rstl::string& GetString() const { return mName; }
  const rstl::string& GetStoredName() const { return mName; } // Guessed name
#else
  uint GetNameHash() const { return mNameHash; }
  uint GetStoredName() const { return mNameHash; } // Guessed name
#endif

  const EPOIType GetPoiType() const { return static_cast< EPOIType >(mType); }
  const CCharAnimTime& GetTime() const { return mTime; }
  void SetTime(const CCharAnimTime& time) { mTime = time; }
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
#if !RSTL_PRIME1
  static uint GetHashForString(const char* str);
#endif

protected:
// TODO: verify that this Prime/Echoes difference is real
  ushort mVersion;
#if RSTL_PRIME1
  rstl::string mName;
#else
  uint mNameHash;
#endif

  ushort mType;
  CCharAnimTime mTime;
  int mIndex;
  bool mUnique;
  float mWeight;
  int mCharIdx;
  int mFlags;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  int mUnk2C;
  CSegId mSegId; // Guessed name
#endif
};

#if !RSTL_PRIME1
inline bool CPOINode::operator>(const CPOINode& other) const { return mTime > other.mTime; }

inline bool CPOINode::operator<(const CPOINode& other) const { return mTime < other.mTime; }
#endif
DECLARE_FULL_SIZE_FOR(CPOINode, RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x34 : RSTL_PRIME1 ? 0x38 : 0x2c)
CHECK_SIZEOF(CPOINode, CPOINode_FULL_SIZE)

#endif // _CPOINODE
