#include "Kyoto/CDvdRequest.hpp"

#include "Kyoto/Alloc/CMemory.hpp"
#if RSTL_CORRUPTION
int CDummyDvdRequest::GetMediaType() const { return kMT_DVD; }

void CDummyDvdRequest::PostCancelRequest() {}

bool CDummyDvdRequest::IsComplete() { return true; }

void CDummyDvdRequest::WaitUntilComplete() {}

CDummyDvdRequest::~CDummyDvdRequest() {}
#endif
