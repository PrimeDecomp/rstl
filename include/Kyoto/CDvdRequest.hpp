#ifndef _CDVDREQUEST
#define _CDVDREQUEST
#include "rstl/static_assert.hpp"
#include "rstl/RstlVersions.h"

#include "dolphin/dvd.h"
#include "rstl/types.h"

class CDvdRequest {
public:
  enum EMediaType {
    kMT_ARAM = 0,
#if RSTL_KYOTO_DVD_REQUEST_READY
    // Wii Prime and Echoes retain ARAM. Corruption numbers NAND first.
    kMT_NAND = RSTL_KYOTO_DVD_REQUEST_MEDIA_TYPE_2 ? 1 : 0,
#endif
    kMT_DVD
  };

  virtual ~CDvdRequest() = 0;           // 8
  virtual void WaitUntilComplete() = 0; // c
#if RSTL_KYOTO_DVD_REQUEST_READY
  virtual bool IsReady() = 0; // Guessed name; native predicate is END or BUSY.
#endif
  virtual bool IsComplete() = 0;        // GC 10, Wii 14
  virtual void PostCancelRequest() = 0; // GC 14, Wii 18
  virtual int GetMediaType() const = 0; // GC 18, Wii 1c
};
DECLARE_FULL_SIZE_FOR(CDvdRequest, 0x4)
CHECK_SIZEOF(CDvdRequest, CDvdRequest_FULL_SIZE)

inline CDvdRequest::~CDvdRequest() {}

class CRealDvdRequest : public CDvdRequest {
public:
  ~CRealDvdRequest();
  void WaitUntilComplete() override;
  bool IsReady(); // Guessed name.
  bool IsComplete() override;
  void PostCancelRequest() override;
  int GetMediaType() const override;

  DVDFileInfo& FileInfo() { return mFileInfo; }

private:
  DVDFileInfo mFileInfo
  #if defined(TARGET_PC)
  {}
  #endif
  ;
};
CHECK_CHILD_SIZEOF(CRealDvdRequest, CDvdRequest, 0x3c)

#if RSTL_CORRUPTION
// Guessed name.
class CDummyDvdRequest : public CDvdRequest {
public:
  CDummyDvdRequest() {}
  ~CDummyDvdRequest();
  void WaitUntilComplete() override;
  bool IsReady() { return true; }
  bool IsComplete() override;
  void PostCancelRequest() override;
  int GetMediaType() const override;
};
CHECK_SIZEOF(CDummyDvdRequest, 0x4)
#endif

#if !defined(TARGET_PC)
class CARAMDvdRequest : public CDvdRequest {
public:
  CARAMDvdRequest(uint i) : mDmaReq(i) {}
  void WaitUntilComplete() override;
  bool IsReady(); // Guessed name.
  bool IsComplete() override;
  void PostCancelRequest() override;
  int GetMediaType() const override;

private:
  uint mDmaReq;
};
CHECK_CHILD_SIZEOF(CARAMDvdRequest, CDvdRequest, 0x4)
#endif // !defined(TARGET_PC)

#endif // _CDVDREQUEST
