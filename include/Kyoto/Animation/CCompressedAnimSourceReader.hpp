#ifndef _CCOMPRESSEDANIMSOURCEREADER
#define _CCOMPRESSEDANIMSOURCEREADER

#include "Kyoto/Animation/CAnimBitStream.hpp"
#include "Kyoto/Animation/CAnimChannelMask.hpp"
#include "Kyoto/Animation/CAnimKeyframeTimes.hpp"
#include "Kyoto/Animation/CAnimSourceReaderBase.hpp"
#include "Kyoto/Animation/CQuantizedAnimFrame.hpp"
#include "Kyoto/Animation/CVisibilityAnimationDataList.hpp"
#include "Kyoto/Animation/TSubAnimTypeToken.hpp"
#include "rstl/static_assert.hpp"

class CCompressedAnimSource;
class CSegStatement;

class CCompressedAnimSourceReader : public CAnimSourceReaderBase {
public:
  CCompressedAnimSourceReader(const TSubAnimTypeToken< CCompressedAnimSource >& source,
                              CCharAnimTime time, const CAnimPOIData* poiData,
                              ushort currentKey = 0, float decodeTime = 0.f);

  // IAnimReader
  ~CCompressedAnimSourceReader() override;
  SAdvancementResults VAdvanceView(const CCharAnimTime& time) override;
#if RSTL_RETAIL_CORRUPTION
  CCharAnimTime VGetCurrentTime() const override;
  SAdvancementResults VGetRootAdvancementResults(const CCharAnimTime& time,
                                                 const CCharAnimTime& startOffset) const override;
  float VGetPhase() const override;
#endif
  CCharAnimTime VGetTimeRemaining() const override;
  CSteadyStateAnimInfo VGetSteadyStateAnimInfo() const override;
  bool VHasOffset(const CSegId& seg) const override;
  CVector3f VGetOffset(const CSegId& seg) const override;
  CQuaternion VGetRotation(const CSegId& seg) const override;
  void VGetSegStatementSet(const CSegIdList& list, CSegStatementSet& set) const override;
  void VGetSegStatementSet(const CSegIdList& list, CSegStatementSet& set,
                           const CCharAnimTime& time) const override;
  void VGetJointData_Linear(const CCharLayoutInfo& layout, CJointData_LinearStorage& storage,
                            const CCharAnimTime& time) const override;
  void VGetJointData_Linear(const CCharLayoutInfo& layout,
                            CJointData_LinearStorage& storage) const override;
  const CVisibilityAnimationDataReader* VGetVisibilityDataAtCurrentTime() const override;
  const CVisibilityAnimationDataReader*
  VGetVisibilityDataAtTime(const CCharAnimTime& time) const override;
  rstl::ownership_transfer< IAnimReader > VClone() const override;
  void VSetPhase(float phase) override;
  SAdvancementResults VGetAdvancementResults(const CCharAnimTime& time,
                                             const CCharAnimTime& startOffset) const override;

  virtual bool VSupportsReverseView() const;                           // Guessed name
  virtual SAdvancementResults VReverseView(const CCharAnimTime& time); // Guessed name

private:
  // Guessed names
  void ResetDecodeState();
  void SeekDecodeTime(const CCharAnimTime& time);
#if RSTL_RETAIL_CORRUPTION
  struct SJointMask {
    SJointMask(const uchar* data, uint size);
    ~SJointMask();
    bool IsEnabled(uint index) const;

    bool mOwnsData;
    uchar mCount;
    const uchar* mValues;
  };

  typedef CQuaternion (*RotationInterpolator)(const short*, const short*, float);
  static CQuaternion InterpolateLegacyRotation(const short* first, const short* second, float t);
  static CQuaternion InterpolatePackedRotation(const short* first, const short* second, float t);
  void ResetRootDecodeState();
  template < bool RootOnly >
  void SeekFrame(const CCharAnimTime& time);
  template < bool RootOnly >
  SAdvancementResults SampleAdvancement(const CCharAnimTime& time,
                                        const CCharAnimTime& startOffset) const;
#endif
  void GetSegStatement(CSegStatement& statement, const CSegId& seg) const;
#if RSTL_RETAIL_CORRUPTION
  CQuaternion InterpolateQuantizedRotation(const short* first, const short* second, float t) const {
    return mInterpolateRotation(first, second, t);
  }
#else
  CQuaternion InterpolateQuantizedRotation(const short* first, const short* second, float t) const;
#endif
  CVector3f InterpolateQuantizedVector(const short* first, const short* second, float t,
                                       float scale) const;
  static void SetDecodeGQR6();

  float GetFrameInterpolantFromTime(float time) const;

  TSubAnimTypeToken< CCompressedAnimSource > mSource; // Guessed name
  ushort mCurrentKey;                                 // Guessed name
  CAnimKeyframeTimes mKeyframeTimes;                  // Guessed name
  CAnimChannelMask mChannelMask;                      // Guessed name
  CAnimBitStream mBitStream;                          // Guessed name
#if RSTL_RETAIL_CORRUPTION
  short* mFrameBuffer; // Guessed name
#else
  short* mFirstFrameBuffer;                           // Guessed name
  short* mSecondFrameBuffer;                          // Guessed name
#endif
  CQuantizedAnimFrame mFirstFrame;                    // Guessed name
  CQuantizedAnimFrame mSecondFrame;                   // Guessed name
  CSteadyStateAnimInfo mSteadyStateInfo;              // Guessed name
  float mDecodeTime;                                  // Guessed name
#if RSTL_RETAIL_CORRUPTION
  RotationInterpolator mInterpolateRotation; // Guessed name
#endif
  CVisibilityAnimationDataList mVisibilityData;       // Guessed name
#if RSTL_RETAIL_CORRUPTION
  SJointMask mJointMask; // Guessed name
#else
  bool mOwnsFrameBuffers;                             // Guessed name
#endif
};
CHECK_SIZEOF(CCompressedAnimSourceReader, RSTL_RETAIL_CORRUPTION ? 0xd0 : 0xec)

#endif // _CCOMPRESSEDANIMSOURCEREADER
