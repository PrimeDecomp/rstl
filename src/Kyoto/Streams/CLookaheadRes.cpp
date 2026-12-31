#include "rstl/RstlVersions.h"
#include "Kyoto/Streams/CLookaheadRes.hpp"

#include "Kyoto/CResLoader.hpp"

#include "Kyoto/Alloc/Assert.hpp"
#include "Kyoto/Alloc/CMemory.hpp"

// CLookaheadRes is named by a Corruption diagnostic; CBufferedDvdRequest is still a guess.

CLookaheadRes::CLookaheadRes(uchar* buffer, TLookaheadFile* file, uint offset, uint size,
                             const rstl::auto_ptr< CDvdRequest >& request, CResLoader* owner)
: mBuffer(buffer)
, mFile(file)
, mOffset(offset)
, mSize(size)
, mReferenceCount(0)
, mInvalid(false)
, mRequest(request)
, mOwner(owner) {}

CLookaheadRes::~CLookaheadRes() {}

void CLookaheadRes::RequestHasDied() {
  RS_VERIFY_THROW(32, mReferenceCount > 0, false,
                  "Trying to kill too many references in CLookaheadRes::RequestHasDied");
  --mReferenceCount;
  if (mReferenceCount == 0) {
    mOwner->KillLookahead(this);
  }
}

rstl::auto_ptr< CBufferedDvdRequest > CLookaheadRes::MakeRequest(uint offset) {
  RS_VERIFY_THROW(52, offset >= mOffset && offset < mOffset + mSize, false,
                  "Trying make an out of range lookahead request");
  ++mReferenceCount;
  return rstl::auto_ptr< CBufferedDvdRequest >(rs_new_line(55) CBufferedDvdRequest(
      this, mRequest.get(), mBuffer.get() + (offset - mOffset)));
}

bool CLookaheadRes::Contains(const TLookaheadFile* file, uint offset, uint size) const {
  if (file != mFile) {
    return false;
  }
  if (offset >= mOffset && offset < mOffset + mSize) {
    if (offset + size > mOffset + mSize) {
      RS_VERIFY_THROW(73, false, false,
                      "How can there be a partial lookahead allocation in here?!");
      return false;
    }
    return true;
  }
  return false;
}

bool CLookaheadRes::Cancel() {
  if (mReferenceCount > 1) {
    return true;
  }
  mInvalid = true;
  mRequest->PostCancelRequest();
  return mRequest->IsComplete();
}

CBufferedDvdRequest::CBufferedDvdRequest(CLookaheadRes* cache, CDvdRequest* request, uchar* buffer)
: mCache(cache), mRequest(request), mBuffer(buffer), mMediaType(request->GetMediaType()) {
  if (mCache != nullptr) {
    mRequest.release();
    mBuffer.release();
  }
}

CBufferedDvdRequest::~CBufferedDvdRequest() {
  if (mCache != nullptr) {
    mCache->RequestHasDied();
    mCache = nullptr;
  }
}

rstl::auto_ptr< uchar >& CBufferedDvdRequest::GetBuffer() {
  RS_VERIFY_THROW(142, GetRequestOwnsMemory(), false,
                  "Trying to take ownership of memory you don't know");
  return mBuffer;
}

void CBufferedDvdRequest::WaitUntilComplete() {
  CDvdRequest* request = mRequest.get();
  if (request != nullptr) {
    request->WaitUntilComplete();
  }
}

#if RSTL_KYOTO_DVD_REQUEST_READY && !RSTL_RETAIL_CORRUPTION
bool CBufferedDvdRequest::IsReady() {
  CDvdRequest* request = mRequest.get();
  if (request == nullptr) {
    return true;
  }
  return request->IsReady();
}
#endif

bool CBufferedDvdRequest::IsComplete() {
  CDvdRequest* request = mRequest.get();
  if (request == nullptr) {
    return true;
  }
  return request->IsComplete();
}

#if RSTL_RETAIL_CORRUPTION
bool CBufferedDvdRequest::IsReady() {
  CDvdRequest* request = mRequest.get();
  if (request == nullptr) {
    return true;
  }
  return request->IsReady();
}
#endif

void CBufferedDvdRequest::PostCancelRequest() {
  CDvdRequest* request = mRequest.get();
  if (request == nullptr) {
    return;
  }
  if (mCache != nullptr) {
    if (mCache->Cancel()) {
      mCache->RequestHasDied();
      mCache = nullptr;
      mRequest = rstl::auto_ptr< CDvdRequest >();
    }
  } else {
    request->PostCancelRequest();
  }
}

int CBufferedDvdRequest::GetMediaType() const { return mMediaType; }
