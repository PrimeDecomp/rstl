#ifndef _CSEGSTATEMENTSET
#define _CSEGSTATEMENTSET
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CCharLayoutInfo.hpp"
#include "Kyoto/Animation/CSegId.hpp"
#include "Kyoto/Animation/CSegStatement.hpp"

class CSegStatementSet {
public:
  virtual ~CSegStatementSet() = 0;
  explicit CSegStatementSet(void* storage);

  CSegStatement& operator[](const CSegId& id) { return mSegData[id.val()]; }
  const CSegStatement& operator[](const CSegId& id) const { return mSegData[id.val()]; }

  CSegStatement& Statement(const CSegId& id) { return mSegData[id.val()]; }
  const CSegStatement& GetData(const CSegId& id) const { return mSegData[id.val()]; }
  void Set(const CSegId& id, const CQuaternion& rotation) { Statement(id).Set(rotation); }
  void Set(const CSegId& id, const CSegStatement& seg) { Statement(id) = seg; }

  void Set(const CSegId& id, const CVector3f& vec) { mSegData[id.val()].Set(vec); }

  void Add(const CSegIdList& list, const CCharLayoutInfo& info, const CSegStatementSet& set,
           float weight);
  // Guessed signature
  void Blend(const CSegIdList& list, const CCharLayoutInfo& info,
             const CSegStatementSet* const* sets, int numSources, const float* weights,
             int numWeights);

protected:
  CSegStatement* mSegData;
};
DECLARE_FULL_SIZE_FOR(CSegStatementSet, 0x8)
CHECK_SIZEOF(CSegStatementSet, CSegStatementSet_FULL_SIZE)

inline CSegStatementSet::~CSegStatementSet() {}

class CStackSegStatementSet : public CSegStatementSet {
public:
  CStackSegStatementSet();

  // CSegStatementSet
  ~CStackSegStatementSet() override;

#if RSTL_ECHOES
private:
  // The two sets in CAnimTreeTweenBase::BlendSegStatementSet are 0xC bytes apart. The
  // constructor and destructor only use the base members, so the extra word is unnamed.
  u32 x8_;
#endif
};
#if RSTL_ECHOES
CHECK_CHILD_SIZEOF(CStackSegStatementSet, CSegStatementSet, 0x4)
#else
CHECK_CHILD_SIZEOF(CStackSegStatementSet, CSegStatementSet, 0x0)
#endif

#endif // _CSEGSTATEMENTSET
