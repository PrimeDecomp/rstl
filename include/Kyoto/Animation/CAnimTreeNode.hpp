#ifndef _CANIMTREENODE
#define _CANIMTREENODE
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "Kyoto/Animation/CCharAnimMemoryMetrics.hpp"

#include "Kyoto/Animation/IAnimReader.hpp"
#include "rstl/pair.hpp"
#include "rstl/rc_ptr.hpp"

#include "rstl/reserved_vector.hpp"
#include "rstl/string.hpp"

class CAnimTreeNode : public IAnimReader {
public:
  // Guessed name
#if RSTL_RETAIL_CORRUPTION
  typedef rstl::ncrc_ptr< CAnimTreeNode > TDirectChild;
#else
  typedef rstl::rc_ptr< CAnimTreeNode > TDirectChild;
#endif

  explicit CAnimTreeNode(const rstl::string& name);
#if RSTL_PRIME1
  ~CAnimTreeNode() override {
    CCharAnimMemoryMetrics::SubtractFromTotalSize(mName.size(), CCharAnimMemoryMetrics::kASS_Two);
  }
#else
  ~CAnimTreeNode() override;
#endif
  bool IsCAnimTreeNode() const override;

  virtual uint Depth() const = 0;
#if RSTL_RETAIL_CORRUPTION
  // Guessed names
  typedef rstl::pair< rstl::rc_ptr< CAnimTreeNode >, rstl::rc_ptr< CAnimTreeNode > > TPrunedTransition;
  virtual bool VCanPruneTransitionTo(const rstl::rc_ptr< CAnimTreeNode >&) const { return false; }
  virtual TPrunedTransition VPruneTransition(CAnimTreeNode* parent);
#endif

  virtual CAnimTreeEffectiveContribution VGetContributionOfHighestInfluence() const = 0;
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  virtual uint VGetNumDirectChildren() const = 0; // Guessed name
#endif

  virtual uint VGetNumChildren() const = 0;
  virtual rstl::ncrc_ptr< CAnimTreeNode > VGetBestUnblendedChild() const = 0;
#if RSTL_PRIME1_DEMO
  // Added after the Prime demo; its own form of the callers is not known yet.
  void VGetWeightedReaders(
      float weight, rstl::reserved_vector< rstl::pair< float, IAnimReader* >, 16 >& out) const;
#else
  virtual void VGetWeightedReaders(
      float weight, rstl::reserved_vector< rstl::pair< float, IAnimReader* >, 16 >& out) const = 0;
#endif
#if RSTL_KYOTO_ANIMATION_ASSET_SETS
  virtual TDirectChild VGetDirectChild(uint index) const = 0; // Guessed name
#endif

#if RSTL_RETAIL_CORRUPTION
  // Guessed name
  TDirectChild GetDirectChild(uint index) const { return VGetDirectChild(index); }
#endif
  CAnimTreeEffectiveContribution GetContributionOfHighestInfluence() const {
    return VGetContributionOfHighestInfluence();
  }

  rstl::ncrc_ptr< CAnimTreeNode > GetBestUnblendedChild() const { return VGetBestUnblendedChild(); }

  const rstl::string& GetPrimitiveName() const { return mName; }

protected:
  // Guessed name
  static void AddNodeSize(uint size) {
#if RSTL_PRIME1
    CCharAnimMemoryMetrics::AddToTotalSize(size, CCharAnimMemoryMetrics::kASS_Two);
#endif
  }

  rstl::string mName;
};
CHECK_CHILD_SIZEOF(CAnimTreeNode, IAnimReader, (RSTL_PRIME1 ? RSTL_VERSION >= RSTL_R3IJ : RSTL_VERSION >= RSTL_R32J) ? 0xc : 0x10)

rstl::ncrc_ptr< CAnimTreeNode > Cast(const rstl::ownership_transfer< IAnimReader >& ptr);

#endif // _CANIMTREENODE
