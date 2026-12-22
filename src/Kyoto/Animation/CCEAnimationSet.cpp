#define RS_TTOKEN_FILE "TToken.H"

#include "Kyoto/Animation/CCEAnimationSet.hpp"

#include "Kyoto/Alloc/CMemory.hpp"
#include "Kyoto/Animation/CMetaTransFactory.hpp"
#include "Kyoto/CFactoryMgr.hpp"
#include "Kyoto/Streams/CInputStream.hpp"
#include "Kyoto/Streams/CMemoryInStream.hpp"
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
#define RS_TTOKEN_FILE "TToken.H"

CCEAnimationSet::CCEAnimationSet(CInputStream& in)
: mTableCount(in.Get< ushort >())
, mTransitions(in)
, mHalfTransitions(in)
, mDefaultTransition(CMetaTransFactory::CreateMetaTrans(in))
, mAdditiveAnimations(in)
, mDefaultAdditiveAnimation(in)
, mPOIDatabase(in) {}

CFactoryFnReturn FCEAnimationSetFactory(const SObjectTag& tag,
                                        const rstl::auto_ptr< uchar >& buffer, int size,
                                        const CVParamTransfer& xfer) {
  CMemoryInStream in(buffer.get(), size);
  return rs_new_line(35) CCEAnimationSet(in);
}
#else

CCEAnimationSet::CCEAnimationSet(CInputStream& in)
: mTableCount(in.Get< ushort >())
, mAnimations(in)
, mTransitions(in)
, mDefaultTransition(CMetaTransFactory::CreateMetaTrans(in))
, mAdditiveAnimations(StreamAdditiveAnimInfoList(mTableCount, in))
, mDefaultAdditiveAnimation(StreamDefaultAdditiveAnimInfo(mTableCount, in))
, mHalfTransitions(StreamHalfTransitions(mTableCount, in))
, mEventSets(StreamEventSetList(mTableCount, in)) {}

CCEAnimationSet::AdditiveAnimationList
CCEAnimationSet::StreamAdditiveAnimInfoList(ushort tableCount, CInputStream& in) {
  if (tableCount > 1) {
    return AdditiveAnimationList(in);
  }

  return AdditiveAnimationList();
}

CAdditiveAnimationInfo CCEAnimationSet::StreamDefaultAdditiveAnimInfo(ushort tableCount,
                                                                      CInputStream& in) {
  if (tableCount > 1) {
    return CAdditiveAnimationInfo(in);
  }

  return CAdditiveAnimationInfo(0.f, 0.f);
}

CCEAnimationSet::HalfTransitionList CCEAnimationSet::StreamHalfTransitions(ushort tableCount,
                                                                           CInputStream& in) {
  if (tableCount > 2) {
    return HalfTransitionList(in);
  }

  return HalfTransitionList();
}

// Guessed name.
CCEAnimationSet::EventSetList CCEAnimationSet::StreamEventSetList(ushort tableCount,
                                                                  CInputStream& in) {
  if (tableCount > 3) {
    return EventSetList(in);
  }

  return EventSetList();
}
#endif
