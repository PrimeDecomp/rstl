#include <Kyoto/Audio/CSfxHandle.hpp>

uint CSfxHandle::mRefCount = 0;

#if RSTL_PRIME1_DEMO
CSfxHandle::CSfxHandle() : mID(0) {}
#endif

CSfxHandle::CSfxHandle(uint value) : mID((++mRefCount << 14) | (value & 0xFFF)) {}

#if RSTL_PRIME1_DEMO
CSfxHandle::CSfxHandle(const CSfxHandle& other) : mID(other.mID) {}

bool CSfxHandle::operator==(const CSfxHandle& other) const { return mID == other.mID; }

bool CSfxHandle::operator!=(const CSfxHandle& other) const { return mID != other.mID; }

CSfxHandle& CSfxHandle::operator=(const CSfxHandle& other) {
  if (this != &other) {
    mID = other.mID;
  }
  return *this;
}

uint CSfxHandle::GetIndex() const { return mID & 0xFFF; }

CSfxHandle CSfxHandle::NullHandle() { return CSfxHandle(); }
#endif
