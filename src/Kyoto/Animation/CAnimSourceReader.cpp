#include "rstl/RstlVersions.h"
#include "Kyoto/Animation/CAnimSourceReader.hpp"
#include "Kyoto/Animation/CCharAnimTime.hpp"
#include "Kyoto/Math/CloseEnough.hpp"

CAnimSourceReader::CAnimSourceReader(const TSubAnimTypeToken< CAnimSource >& source,
                                     const CCharAnimTime& time
                                         IF_NOT_RSTL_PRIME1(, const CAnimPOIData* poiData))
: CAnimSourceReaderBase(rs_new_line(31) CAnimSourceInfo(source) IF_NOT_RSTL_PRIME1(, poiData))
, mSource(source)
, mSteadyStateInfo(mSource->GetSteadyStateAnimInfo(time)) {
  PostConstruct(time);
}

SAdvancementResults CAnimSourceReader::VAdvanceView(const CCharAnimTime& dt) {

  const CCharAnimTime previousTime = mCurTime;
  const CCharAnimTime& duration = mSource->GetAnimationDuration();
  if (previousTime == duration) {
    mCurTime = CCharAnimTime::ZeroFlat();
    ResetPassedPOICounts();

    return SAdvancementResults(dt, CAdvancementDeltas(
            ));
  }
  if (dt.EqualsZero()) {
    return SAdvancementResults(CCharAnimTime::ZeroFlat(), CAdvancementDeltas(
            ));

  }

  mCurTime += dt;
  CCharAnimTime remainingTime = CCharAnimTime::ZeroFlat();
  if (mCurTime > duration) {
    remainingTime = mCurTime - duration;
    mCurTime = duration;
  }
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  if (close_enough(mCurTime.GetSeconds(), duration.GetSeconds())) {
    mCurTime = duration;
  }
#endif
  if (HasPOIData(*mSource)) {
    UpdatePOIStates();
  }

  const CSegId root = CSegId::Root();
  const CQuaternion oldRotation = mSource->GetRotation(root, previousTime);
  const CQuaternion newRotation = mSource->GetRotation(root, mCurTime);
  const CQuaternion inverseOldRotation = oldRotation.BuildInverted();
  CVector3f offset(0.f, 0.f, 0.f);
  if (mSource->HasOffset(root)) {
    const CVector3f oldOffset = mSource->GetOffset(root, previousTime);
    const CVector3f newOffset = mSource->GetOffset(root, mCurTime);
    offset = newOffset - oldOffset;
    const CQuaternion inverseNewRotation = newRotation.BuildInverted();
    const CMatrix3f inverseRotation = inverseNewRotation.BuildTransform();
    offset = inverseRotation * offset;
  }
#if RSTL_RETAIL_CORRUPTION
  const CQuaternion rotation = (newRotation * inverseOldRotation).BuildNormalized();
  return SAdvancementResults(remainingTime, CAdvancementDeltas(offset, rotation));
#else
  return SAdvancementResults(remainingTime,
                             CAdvancementDeltas(offset, newRotation * inverseOldRotation));
#endif

}

CCharAnimTime CAnimSourceReader::VGetTimeRemaining() const {
  return mSource->GetAnimationDuration() - mCurTime;
}

CSteadyStateAnimInfo CAnimSourceReader::VGetSteadyStateAnimInfo() const {
  return mSteadyStateInfo;
}

bool CAnimSourceReader::VHasOffset(const CSegId& seg) const {
  return mSource->HasOffset(seg);
}

CVector3f CAnimSourceReader::VGetOffset(const CSegId& seg) const {
  return mSource->GetOffset(seg, mCurTime);
}

CVector3f CAnimSourceReader::VGetOffset(const CSegId& seg, const CCharAnimTime& time) const {
  return mSource->GetOffset(seg, time);
}

CQuaternion CAnimSourceReader::VGetRotation(const CSegId& seg) const {
  return mSource->GetRotation(seg, mCurTime);
}

void CAnimSourceReader::VGetSegStatementSet(const CSegIdList& list, CSegStatementSet& set) const {
  mSource->GetSegStatementSet(list, set, mCurTime);
}

void CAnimSourceReader::VGetSegStatementSet(const CSegIdList& list, CSegStatementSet& set,
                                            const CCharAnimTime& time) const {
  mSource->GetSegStatementSet(list, set, time);
}

#if !RSTL_PRIME1

void CAnimSourceReader::VGetJointData_Linear(const CCharLayoutInfo& layout,
                                             CJointData_LinearStorage& data,
                                             const CCharAnimTime& time) const {
  mSource->GetJointData_Linear(layout, data, time);
}
#if RSTL_KYOTO_ANIMATION_ASSET_SETS

const CVisibilityAnimationDataReader* CAnimSourceReader::VGetVisibilityDataAtCurrentTime() const {
  return mSource->GetVisibilityDataAtTime(mCurTime);
}

const CVisibilityAnimationDataReader*
CAnimSourceReader::VGetVisibilityDataAtTime(const CCharAnimTime& time) const {
  return mSource->GetVisibilityDataAtTime(time);
}
#endif

void CAnimSourceReader::VGetJointData_Linear(const CCharLayoutInfo& layout,
                                             CJointData_LinearStorage& data) const {
  mSource->GetJointData_Linear(layout, data, mCurTime);
}
#endif

rstl::ownership_transfer< IAnimReader > CAnimSourceReader::VClone() const {
  return rstl::ownership_transfer< IAnimReader >(rs_new_line(212) CAnimSourceReader(
      mSource, IF_NOT_RSTL_PRIME1(mPOIData, ) mCurTime, mSteadyStateInfo,
#if RSTL_RETAIL_CORRUPTION
      mPassedParticleCount, mPassedAssetSoundCount, mPassedAssetCount,
#elif RSTL_KYOTO_ANIMATION_ASSET_SETS
      mPassedBoolCount,
      mPassedParticleCount, mPassedSoundCount, mPassedAssetSoundCount, mPassedAssetCount,
      mBoolStates,
#else
      mPassedBoolCount, mPassedIntCount, mPassedParticleCount, mPassedSoundCount, mBoolStates, mInt32States,
#endif
      mParticleStates));
}

SAdvancementResults CAnimSourceReader::VReverseView(const CCharAnimTime& dt) {

  const CCharAnimTime previousTime = mCurTime;
  const CCharAnimTime& duration = mSource->GetAnimationDuration();
  if (previousTime.EqualsZero()) {
    mCurTime = duration;
    return SAdvancementResults(dt, CAdvancementDeltas(
            ));

  }
  if (dt.EqualsZero()) {
    return SAdvancementResults(CCharAnimTime::ZeroFlat(), CAdvancementDeltas(
            ));

  }

  mCurTime -= dt;
  CCharAnimTime remainingTime = CCharAnimTime::ZeroFlat();
  if (mCurTime < CCharAnimTime()) {
    remainingTime = CCharAnimTime() - mCurTime;
    mCurTime = CCharAnimTime();
  }

  const CSegId root = CSegId::Root();
  const CQuaternion oldRotation = mSource->GetRotation(root, previousTime);
  const CQuaternion newRotation = mSource->GetRotation(root, mCurTime);
  const CQuaternion inverseOldRotation = oldRotation.BuildInverted();
  CVector3f offset(0.f, 0.f, 0.f);
  if (mSource->HasOffset(root)) {
    const CVector3f oldOffset = mSource->GetOffset(root, previousTime);
    const CVector3f newOffset = mSource->GetOffset(root, mCurTime);
    offset = newOffset - oldOffset;
    const CQuaternion inverseNewRotation = newRotation.BuildInverted();
    const CMatrix3f inverseRotation = inverseNewRotation.BuildTransform();
    offset = inverseRotation * offset;
  }
#if RSTL_RETAIL_CORRUPTION
  const CQuaternion rotation = (newRotation * inverseOldRotation).BuildNormalized();
  return SAdvancementResults(remainingTime, CAdvancementDeltas(offset, rotation));
#else
  return SAdvancementResults(remainingTime,
                             CAdvancementDeltas(offset, newRotation * inverseOldRotation));
#endif

}

void CAnimSourceReader::VSetPhase(float phase) {
  const CSteadyStateAnimInfo& steadyStateInfo = mSource->GetSteadyStateAnimInfo(mCurTime);
  const CCharAnimTime duration = steadyStateInfo.GetDuration();
  mCurTime = CCharAnimTime(phase * duration.GetSeconds());
  if (HasPOIData(*mSource)) {
    UpdatePOIStates();
    if (!mCurTime.GreaterThanZero()) {
      ResetPassedPOICounts();
    }
  }
}

bool CAnimSourceReader::VSupportsReverseView() const { return true; }

SAdvancementResults
CAnimSourceReader::VGetAdvancementResults(const CCharAnimTime& dt,
                                          const CCharAnimTime& startOffset) const {
  const CCharAnimTime previousTime = mCurTime + startOffset;
  CCharAnimTime currentTime = mCurTime + startOffset;
  const CCharAnimTime& duration = mSource->GetAnimationDuration();
  if (previousTime >= duration) {
    return SAdvancementResults(dt, CAdvancementDeltas(
            ));

  }
  if (dt.EqualsZero()) {
    return SAdvancementResults(CCharAnimTime::ZeroFlat(), CAdvancementDeltas(
            ));

  }

  currentTime += dt;
  CCharAnimTime remainingTime = CCharAnimTime::ZeroFlat();
  if (currentTime > duration) {
    remainingTime = currentTime - duration;
    currentTime = duration;
  }

  const CSegId root = CSegId::Root();
  CVector3f offset(0.f, 0.f, 0.f);
  const CQuaternion oldRotation = mSource->GetRotation(root, previousTime);
  const CQuaternion newRotation = mSource->GetRotation(root, currentTime);
  const CQuaternion inverseOldRotation = oldRotation.BuildInverted();
  if (mSource->HasOffset(root)) {
    const CVector3f oldOffset = mSource->GetOffset(root, previousTime);
    const CVector3f newOffset = mSource->GetOffset(root, currentTime);
    offset = newOffset - oldOffset;
    const CQuaternion inverseNewRotation = newRotation.BuildInverted();
    const CMatrix3f inverseRotation = inverseNewRotation.BuildTransform();
    offset = inverseRotation * offset;
  }
#if RSTL_RETAIL_CORRUPTION
  const CQuaternion rotation = (newRotation * inverseOldRotation).BuildNormalized();
  return SAdvancementResults(remainingTime, CAdvancementDeltas(offset, rotation));
#else
  return SAdvancementResults(remainingTime,
                             CAdvancementDeltas(offset, newRotation * inverseOldRotation));
#endif

}

#if !RSTL_PRIME1
CAnimSourceReader::~CAnimSourceReader() {}
#endif

#if RSTL_RETAIL_CORRUPTION
CCharAnimTime CAnimSourceReader::VGetCurrentTime() const {
  return mCurTime;
}

float CAnimSourceReader::VGetPhase() const {
  const CSteadyStateAnimInfo& steadyStateInfo = mSource->GetSteadyStateAnimInfo(mCurTime);
  const CCharAnimTime duration = steadyStateInfo.GetDuration();
  if (duration.GreaterThanZero()) {
    return rstl::min_val(1.f, rstl::max_val(0.f, mCurTime.GetSeconds() / duration.GetSeconds()));
  }
  return 0.f;
}
#endif
