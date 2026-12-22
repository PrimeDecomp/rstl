#ifndef _IMETAANIM
#define _IMETAANIM
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CAnimTreeNode.hpp"
#include "Kyoto/Animation/CCharAnimTime.hpp"

#include "rstl/optional_object.hpp"
#include "rstl/rc_ptr.hpp"
#include "rstl/set.hpp"
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
#include "rstl/string.hpp"
#endif

class COutputStream;

enum EMetaAnimType { kMAT_Play, kMAT_Blend, kMAT_PhaseBlend, kMAT_Random, kMAT_Sequence };

class CPrimitive;
class CCharAnimTime;
class IAnimReader;
class CAnimSysContext;
class CAnimTreeNode;

class CPreAdvanceIndicator {
public:
  explicit CPreAdvanceIndicator(const CCharAnimTime& time) : mIsTime(true), mTime(time) {}
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  bool IsTime() const { return mIsTime; }
  bool IsString() const { return !mIsTime; }
  const CCharAnimTime& GetTime() const { return mTime; }
#else
  explicit CPreAdvanceIndicator(const char* string);
  bool IsTime() const;
  const CCharAnimTime& GetTime() const;
  bool IsString() const;
  const char* GetString() const;
#endif
#if !RSTL_PRIME1
  uint GetNameHash() const { return mNameHash; } // Guessed name.
#endif

private:
  bool mIsTime;
  CCharAnimTime mTime;
#if RSTL_PRIME1
  char mString[50];
#else
  uint mNameHash;
#endif
};
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
CHECK_SIZEOF(CPreAdvanceIndicator, 0x10)
namespace rstl {
RSTL_DECLARE_TRIVIALLY_CONSTRUCTIBLE(CPreAdvanceIndicator)
} // namespace rstl
#else
CHECK_SIZEOF(CPreAdvanceIndicator, RSTL_PRIME1 ? 0x40 : 0x10)

#if !RSTL_PRIME1
inline bool CPreAdvanceIndicator::IsTime() const { return mIsTime; }
inline bool CPreAdvanceIndicator::IsString() const { return !mIsTime; }
inline const CCharAnimTime& CPreAdvanceIndicator::GetTime() const { return mTime; }
#endif
#if !RSTL_PRIME1

namespace rstl {
RSTL_DECLARE_TRIVIALLY_CONSTRUCTIBLE(CPreAdvanceIndicator)
} // namespace rstl
#endif
#endif

class CMetaAnimTreeBuildOrders {
public:
  static CMetaAnimTreeBuildOrders NoSpecialOrders();
  static CMetaAnimTreeBuildOrders PreAdvanceForAll(const CPreAdvanceIndicator& ind);

  rstl::optional_object< CPreAdvanceIndicator > mRecursiveAdvance;
  rstl::optional_object< CPreAdvanceIndicator > mSingleAdvance;
};
#if !RSTL_PRIME1
CHECK_SIZEOF(CMetaAnimTreeBuildOrders, 0x28)
#endif

class IMetaAnim {
public:
  virtual ~IMetaAnim() = 0;

  virtual rstl::ncrc_ptr< CAnimTreeNode >
  GetAnimationTree(const CAnimSysContext& animSys, const CMetaAnimTreeBuildOrders& orders) const;
  virtual void GetUniquePrimitives(rstl::set< CPrimitive >& primsOut) const = 0;
  virtual EMetaAnimType GetType() const = 0;
  virtual void WriteAnimData(COutputStream& out) const = 0;
  virtual rstl::ncrc_ptr< CAnimTreeNode >
  VGetAnimationTree(const CAnimSysContext& animSys,
                    const CMetaAnimTreeBuildOrders& orders) const = 0;

  void PutTo(COutputStream& out) const;

  static void AdvanceAnim(IAnimReader& anim, const CCharAnimTime& dt);
  static CCharAnimTime GetTime(const CPreAdvanceIndicator& ind, const IAnimReader& anim);
};

inline IMetaAnim::~IMetaAnim() {}

#endif // _IMETAANIM
