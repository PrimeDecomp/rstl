#ifndef _CCEANIMATIONSET
#define _CCEANIMATIONSET

#include "rstl/static_assert.hpp"
#include "Kyoto/Animation/CAdditiveAnimationInfo.hpp"
#include "Kyoto/Animation/CAnimPOIData.hpp"
#include "Kyoto/Animation/CAnimation.hpp"
#include "Kyoto/Animation/CHalfTransition.hpp"
#include "Kyoto/Animation/CTransition.hpp"
#include "Kyoto/Animation/IMetaTrans.hpp"

#include "Kyoto/Animation/CAnimPOIDatabase.hpp"
#include "rstl/auto_ptr.hpp"
#include "rstl/construct.hpp"
#include "rstl/pair.hpp"
#include "rstl/rc_ptr.hpp"
#include "rstl/vector.hpp"

class CFactoryFnReturn;
class CInputStream;
class CVParamTransfer;
class SObjectTag;

class CCEAnimationSet {
public:
  typedef rstl::vector< CAnimation > AnimationList;
  typedef rstl::vector< CTransition > TransitionList;
  typedef rstl::vector< CHalfTransition > HalfTransitionList;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  typedef rstl::vector< rstl::pair< CAssetId, CAdditiveAnimationInfo > > AdditiveAnimationList;
#else
  typedef rstl::vector< rstl::pair< uint, CAdditiveAnimationInfo > > AdditiveAnimationList;
#endif
  typedef rstl::vector< CAnimPOIData > EventSetList; // Guessed name.

  explicit CCEAnimationSet(CInputStream& in);

  const TransitionList& GetTransitions() const { return mTransitions; }
  const HalfTransitionList& GetHalfTransitions() const { return mHalfTransitions; }
  const rstl::rc_ptr< IMetaTrans >& GetDefaultTransition() const { return mDefaultTransition; }
  const AdditiveAnimationList& GetAdditiveAnimInfoList() const { return mAdditiveAnimations; }
  const CAdditiveAnimationInfo& GetDefaultAdditiveAnimInfo() const {
    return mDefaultAdditiveAnimation;
  }
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  const CAnimPOIDatabase& GetPOIDatabase() const { return mPOIDatabase; } // Guessed name
#else
  const AnimationList& GetAnimations() const { return mAnimations; }
  const EventSetList& GetEventSets() const { return mEventSets; } // Guessed name.
#endif

  static AdditiveAnimationList StreamAdditiveAnimInfoList(ushort tableCount, CInputStream& in);
  static CAdditiveAnimationInfo StreamDefaultAdditiveAnimInfo(ushort tableCount, CInputStream& in);
  static HalfTransitionList StreamHalfTransitions(ushort tableCount, CInputStream& in);
  static EventSetList StreamEventSetList(ushort tableCount, CInputStream& in); // Guessed name.

private:
  ushort mTableCount;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  TransitionList mTransitions;
  HalfTransitionList mHalfTransitions;
  rstl::rc_ptr< IMetaTrans > mDefaultTransition;
  AdditiveAnimationList mAdditiveAnimations;
  CAdditiveAnimationInfo mDefaultAdditiveAnimation;
  CAnimPOIDatabase mPOIDatabase;
#else
  AnimationList mAnimations;
  TransitionList mTransitions;
  rstl::rc_ptr< IMetaTrans > mDefaultTransition;
  AdditiveAnimationList mAdditiveAnimations;
  CAdditiveAnimationInfo mDefaultAdditiveAnimation;
  HalfTransitionList mHalfTransitions;
  EventSetList mEventSets; // Guessed name: embedded animation event data.
#endif
};
CHECK_SIZEOF(CCEAnimationSet, RSTL_KYOTO_ANIMATION_ASSET_SETS ? 0x5c : 0x64)

CFactoryFnReturn FCEAnimationSetFactory(const SObjectTag& tag,
                                        const rstl::auto_ptr< uchar >& buffer, int size,
                                        const CVParamTransfer& xfer); // Guessed name

#endif // _CCEANIMATIONSET
