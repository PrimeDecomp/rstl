#ifndef _IMETAANIM
#define _IMETAANIM
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CAnimTreeNode.hpp"
#include "Kyoto/Animation/CCharAnimTime.hpp"
#include "Kyoto/Animation/CPOIFilter.hpp"

#include "rstl/optional_object.hpp"
#include "rstl/rc_ptr.hpp"
#include "rstl/set.hpp"
#include "rstl/string.hpp"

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
  explicit CPreAdvanceIndicator(const char* string);
  bool IsTime() const;
  const CCharAnimTime& GetTime() const;
  bool IsString() const;
  const char* GetString() const;
  TPOIName GetName() const; // Guessed name

private:
  bool mIsTime;
  CCharAnimTime mTime;
#if RSTL_PRIME1
  char mString[50];
#else
  uint mNameHash;
#endif
};
CHECK_SIZEOF(CPreAdvanceIndicator, RSTL_PRIME1 ? 0x40 : 0x10)

#if RSTL_PRIME1
inline TPOIName CPreAdvanceIndicator::GetName() const { return GetString(); }
#else
inline bool CPreAdvanceIndicator::IsTime() const { return mIsTime; }
inline bool CPreAdvanceIndicator::IsString() const { return !mIsTime; }
inline const CCharAnimTime& CPreAdvanceIndicator::GetTime() const { return mTime; }
inline TPOIName CPreAdvanceIndicator::GetName() const { return mNameHash; }

namespace rstl {
RSTL_DECLARE_TRIVIALLY_CONSTRUCTIBLE(CPreAdvanceIndicator)
} // namespace rstl
#endif

class CMetaAnimTreeBuildOrders {
public:
  static CMetaAnimTreeBuildOrders NoSpecialOrders();
  static CMetaAnimTreeBuildOrders PreAdvanceForAll(const CPreAdvanceIndicator& ind);

  rstl::optional_object< CPreAdvanceIndicator > mRecursiveAdvance;
  rstl::optional_object< CPreAdvanceIndicator > mSingleAdvance;
};
CHECK_SIZEOF(CMetaAnimTreeBuildOrders, RSTL_PRIME1 ? 0x88 : 0x28)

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
