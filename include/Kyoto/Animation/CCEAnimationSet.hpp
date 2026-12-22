#ifndef _CCEANIMATIONSET
#define _CCEANIMATIONSET

#include "rstl/static_assert.hpp"
#include "Kyoto/Animation/CAdditiveAnimationInfo.hpp"
#include "Kyoto/Animation/CAnimPOIData.hpp"
#include "Kyoto/Animation/CAnimation.hpp"
#include "Kyoto/Animation/CHalfTransition.hpp"
#include "Kyoto/Animation/CTransition.hpp"
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "Kyoto/Animation/IMetaAnim.hpp"
#endif
#include "Kyoto/Animation/IMetaTrans.hpp"

#include "rstl/construct.hpp"
#include "rstl/pair.hpp"
#include "rstl/vector.hpp"
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#include "Kyoto/Animation/CAnimPOIDatabase.hpp"
#include "Kyoto/CAssetId.hpp"
#include "rstl/auto_ptr.hpp"
#include "rstl/rc_ptr.hpp"
#endif
class CFactoryFnReturn;
class CInputStream;
class CVParamTransfer;
class SObjectTag;

class CCEAnimationSet {
public:
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  typedef rstl::vector< CAnimation > AnimationList;
#endif
  typedef rstl::vector< CTransition > TransitionList;
  typedef rstl::vector< CHalfTransition > HalfTransitionList;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  typedef rstl::vector< rstl::pair< CAssetId, CAdditiveAnimationInfo > > AdditiveAnimationList;
#else
  typedef rstl::vector< rstl::pair< uint, CAdditiveAnimationInfo > > AdditiveAnimationList;
  typedef rstl::vector< CAnimPOIData > EventSetList; // Guessed name.
#endif

  explicit CCEAnimationSet(CInputStream& in);

#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  ~CCEAnimationSet() {}
#else
  const AnimationList& GetAnimations() const { return mAnimations; }
#endif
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
  const EventSetList& GetEventSets() const { return mEventSets; } // Guessed name.

  static AdditiveAnimationList StreamAdditiveAnimInfoList(ushort tableCount, CInputStream& in);
  static CAdditiveAnimationInfo StreamDefaultAdditiveAnimInfo(ushort tableCount, CInputStream& in);
  static HalfTransitionList StreamHalfTransitions(ushort tableCount, CInputStream& in);
  static EventSetList StreamEventSetList(ushort tableCount, CInputStream& in); // Guessed name.
#endif

private:
  ushort mTableCount;
#if !RSTL_KYOTO_ANIMATION_ASSET_SETS
  AnimationList mAnimations;
#endif
  TransitionList mTransitions;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  HalfTransitionList mHalfTransitions;
#endif
  rstl::rc_ptr< IMetaTrans > mDefaultTransition;
  AdditiveAnimationList mAdditiveAnimations;
  CAdditiveAnimationInfo mDefaultAdditiveAnimation;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  CAnimPOIDatabase mPOIDatabase;
#else
  HalfTransitionList mHalfTransitions;
  EventSetList mEventSets; // Guessed name: embedded animation event data.
#endif
};
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
CHECK_SIZEOF(CCEAnimationSet, 0x5c)
CFactoryFnReturn FCEAnimationSetFactory(const SObjectTag& tag,
                                        const rstl::auto_ptr< uchar >& buffer, int size,
                                        const CVParamTransfer& xfer); // Guessed name
#else
CHECK_SIZEOF(CCEAnimationSet, 0x64)
#endif

#endif // _CCEANIMATIONSET
