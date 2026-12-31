#ifndef _CTEXTREGION
#define _CTEXTREGION

#include "rstl/RstlVersions.h"

#if RSTL_RETAIL_CORRUPTION
#include "Kyoto/Math/CVector2i.hpp"
#include "rstl/algorithm.hpp"
#include "rstl/pair.hpp"
#include "rstl/reserved_vector.hpp"
#include "rstl/static_assert.hpp"
#include "rstl/string.hpp"

// Guessed name
struct CTextRegion {
  // Guessed name
  struct SRegionData {
    rstl::string x0_;
    rstl::reserved_vector< rstl::string, 5 > xc_;
    rstl::reserved_vector< rstl::string, 5 > x4c_;
    rstl::reserved_vector< rstl::string, 9 > x8c_;
    rstl::string xfc_;
    int x108_;
    uchar x10c_;

    bool operator==(const SRegionData& other) const {
      return x0_ == other.x0_ && xc_.size() == other.xc_.size() &&
             rstl::mismatch(xc_.begin(), xc_.end(), other.xc_.begin()).first == xc_.end() &&
             x4c_.size() == other.x4c_.size() &&
             rstl::mismatch(x4c_.begin(), x4c_.end(), other.x4c_.begin()).first == x4c_.end() &&
             x8c_.size() == other.x8c_.size() &&
             rstl::mismatch(x8c_.begin(), x8c_.end(), other.x8c_.begin()).first == x8c_.end() &&
             xfc_ == other.xfc_ && x108_ == other.x108_ && (x10c_ & 0xf0) == (other.x10c_ & 0xf0);
    }
  };

  rstl::pair< CVector2i, CVector2i > mBounds;
  SRegionData mData;
  bool x120_;

  CTextRegion(const rstl::pair< CVector2i, CVector2i >& bounds, const SRegionData& data, bool flag)
  : mBounds(bounds), mData(data), x120_(flag) {}

  void Translate(const CVector2i& delta) {
    mBounds.first = mBounds.first + delta;
    mBounds.second = mBounds.second + delta;
  }

  void Accumulate(const CVector2i& point) {
    if (point.GetX() < mBounds.first.GetX()) {
      mBounds.first.SetX(point.GetX());
    }
    if (point.GetX() > mBounds.second.GetX()) {
      mBounds.second.SetX(point.GetX());
    }
    if (point.GetY() < mBounds.first.GetY()) {
      mBounds.first.SetY(point.GetY());
    }
    if (point.GetY() > mBounds.second.GetY()) {
      mBounds.second.SetY(point.GetY());
    }
  }
};

CHECK_SIZEOF(CTextRegion, 0x124)
#endif

#endif // _CTEXTREGION
