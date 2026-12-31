#include "Kyoto/Animation/CCharAnimTime.hpp"

#include "Kyoto/Streams/CInputStream.hpp"
#include "Kyoto/Streams/COutputStream.hpp"

#include <rstl/math.hpp>

CCharAnimTime::CCharAnimTime(CInputStream& in)
: mTime(in.Get< float >())
#if RSTL_PRIME1
, mType(EType(in.Get< int >()))
#else
, mType(EType(in.ReadLong()))
#endif
{}

CCharAnimTime::CCharAnimTime(float time) : mTime(time) {
  if (time == 0.f) {
    mType = kT_ZeroSteady;
  } else {
    mType = kT_NonZero;
  }
}

bool CCharAnimTime::operator<(const CCharAnimTime& other) const {
  if (mType == kT_NonZero) {
    if (other.mType == kT_NonZero) {
      return mTime < other.mTime;
    }

    return other.EqualsZero() ? mTime < 0.f : other.mTime > 0.f;
  }

  if (EqualsZero()) {
    if (other.EqualsZero()) {

      return ZeroOrdering() < other.ZeroOrdering();
    }
    if (other.mType == kT_NonZero) {
      return 0.f < other.mTime;
    }
    return other.mTime > 0.f;
  }

  if (other.mType == kT_Infinity) {
    if (mTime < 0.f && other.mTime > 0.f) {
      return true;
    }
    return false;
  }

  return mTime < 0.f;
}

bool CCharAnimTime::operator==(const CCharAnimTime& other) const {
#if RSTL_PRIME1
  int iVar1;
  int iVar3;
#endif
  if (mType == kT_NonZero) {
    if (other.mType == kT_NonZero) {
      return mTime == other.mTime;
    }
// TODO: verify that this Prime/Echoes difference is real
#if RSTL_PRIME1
    return other.EqualsZero() ? false : false;
#else
    if (other.EqualsZero()) {
      return false;
    }
    return false;
#endif
  }

  if (EqualsZero()) {
    if (other.EqualsZero()) {
      return ZeroOrdering() == other.ZeroOrdering();
    }
    return false;
  }

  if (other.mType == kT_Infinity) {
    return mTime * other.mTime > 0.f;
  }
  return false;
}

bool CCharAnimTime::operator!=(const CCharAnimTime& other) const { return !(*this == other); }

bool CCharAnimTime::operator>(const CCharAnimTime& other) const {
  return !(*this == other) && !(*this < other);
}

float CCharAnimTime::operator/(const CCharAnimTime& other) const {
  if (EqualsZero())
    return 0.f;

  return mTime / other.mTime;
}

#if RSTL_RETAIL_CORRUPTION
CCharAnimTime CCharAnimTime::operator/(float other) const {
  if (other == 0.f) {
    // A nonnegative numerator produces negative infinity for either sign of zero.
    return !IsNonNegative() ? Infinity() : NegativeInfinity();
  }

  if (EqualsZero()) {
    return ZeroSignScale(other);
  }

  return CCharAnimTime(mTime / other);
}
#endif

CCharAnimTime CCharAnimTime::operator*(const float& other) const {
  if (other == 0.f) {
    return ZeroFlat();
  }

  if (EqualsZero()) {
    return ZeroSignScale(other);
  }

  return CCharAnimTime(mTime * other);
}

CCharAnimTime CCharAnimTime::operator-(const CCharAnimTime& other) const {
  if (mType == kT_Infinity || other.mType == kT_Infinity) {
    if (mType == kT_Infinity && other.mType == kT_Infinity) {
      if (other.mTime == mTime) {
        return ZeroFlat();
      }
      return *this;
    }

    if (mType == kT_Infinity) {
      return *this;
    }

    return CCharAnimTime(kT_Infinity, -other.mTime);
  }

  if (EqualsZero() && other.EqualsZero()) {
    int ordering = ZeroOrdering() - other.ZeroOrdering();

    return CCharAnimTime(ZeroTypeFromOrdering(ordering), 0.f);
  }
  return CCharAnimTime(mTime - other.mTime);
}

CCharAnimTime CCharAnimTime::operator+(const CCharAnimTime& other) const {
  if (mType == kT_Infinity || other.mType == kT_Infinity) {
    if (mType == kT_Infinity && other.mType == kT_Infinity) {
      if (other.mTime == mTime) {
        return *this;
      }
      return ZeroFlat();
    }

    if (mType == kT_Infinity) {
      return *this;
    }

    return other;
  }

  if (EqualsZero() && other.EqualsZero()) {
    return CCharAnimTime(ZeroTypeFromOrdering(rstl::max_val(
                             -1, rstl::min_val(ZeroOrdering() + other.ZeroOrdering(), 1))),
                         0.f);
  }
  return CCharAnimTime(mTime + other.mTime);
}

const CCharAnimTime& CCharAnimTime::operator+=(const CCharAnimTime& other) {
  return *this = *this + other;
}

const CCharAnimTime& CCharAnimTime::operator-=(const CCharAnimTime& other) {
  return *this = *this - other;
}

bool CCharAnimTime::operator<=(const CCharAnimTime& other) const {
  return *this == other || *this < other;
}

bool CCharAnimTime::operator>=(const CCharAnimTime& other) const {
  return *this == other || *this > other;
}

bool CCharAnimTime::GreaterThanZero() const {
  if (EqualsZero())
    return false;
  return mTime > 0.f;
}

#if RSTL_RETAIL_CORRUPTION
bool CCharAnimTime::IsNonNegative() const {
  return (EqualsZero() && mType != kT_ZeroDecreasing) || GreaterThanZero();
}
#endif

bool CCharAnimTime::EqualsZero() const {
  return mType == kT_ZeroIncreasing || mType == kT_ZeroSteady || mType == kT_ZeroDecreasing ||
         mTime == 0.f;
}

void CCharAnimTime::PutTo(COutputStream& out) const {
  out.Put(mTime);
  out.WriteUint32(mType);
}
