#ifndef _CRESLOADER
#define _CRESLOADER

#include "Kyoto/CDvdRequest.hpp"
#if RSTL_RETAIL_CORRUPTION
#include "Kyoto/Alloc/IAllocator.hpp"
#include <dolphin/os.h>
#endif
#include "Kyoto/CPakFile.hpp"
#include "Kyoto/SObjectTag.hpp"
#include "rstl/RstlVersions.h"
#include "rstl/auto_ptr.hpp"
#include "rstl/list.hpp"
#include "rstl/pair.hpp"
#include "rstl/static_assert.hpp"
#include "rstl/string.hpp"
#include "rstl/types.h"
#include "rstl/vector.hpp"

#if !RSTL_PRIME1
#include "Kyoto/Streams/CLookaheadRes.hpp"
#endif

class CDvdRequest;
class CInputStream;

class CBufferedDvdRequest;

class CResLoader {
public:
  typedef rstl::list< rstl::auto_ptr< CPakFile > > PakList;
  typedef CPakFile::CResInfo ResInfo;
#if !RSTL_PRIME1
  typedef rstl::list< CLookaheadRes > GroupCacheList;
#endif

  enum ECompressionType {
    kCompressionType_Uncompressed,
    kCompressionType_Compressed,
  };
  CResLoader();
  ~CResLoader();
  void MoveToCorrectLoadedList(const rstl::auto_ptr< CPakFile >& pak);
  bool CacheFromPak(RSTL_PRIME1_CONST CPakFile& pak, CAssetId asset) const;

  bool CacheFromPakForLoad(CPakFile& pak, CAssetId asset);
  CPakFile* FindResourceForLoad(const SObjectTag& tag);
  CPakFile* FindResourceForLoad(RSTL_PRIME1_CONST CAssetId asset);

#if RSTL_KYOTO_RES_LOADER_NETWORK_LOOKUP
  void FindResource(const SObjectTag& tag);
#else
  CPakFile* FindResource(const SObjectTag& tag);
#endif
  bool ResourceExists(CAssetId asset);

  void ClearCache();
  void AsyncIdlePakLoading();
  bool AreAllPaksLoaded() const;
  const SObjectTag* GetResourceIdByName(const char* name) const;
#if RSTL_RETAIL_CORRUPTION && RSTL_VERSION != RSTL_RM3E
  const char* GetResourceNameById(CAssetId id) const;
#endif
  FourCC GetResourceTypeById(CAssetId asset) const;
  bool ResourceExists(const SObjectTag& tag) const;

  uint ResourceSize(const SObjectTag& tag) const;
  uint GetResourceOffset(const SObjectTag& tag) const;

  ECompressionType GetResourceCompression(const SObjectTag& tag) const;
  CDvdRequest* LoadResourceAsync(const SObjectTag& tag, char* extBuf);
#if RSTL_RETAIL_CORRUPTION
  CBufferedDvdRequest* LoadResourceAsync(const SObjectTag& tag,
                                         IAllocator::EHint hint = IAllocator::kHI_None);
  CDvdRequest* LoadResourcePartAsync(const SObjectTag& tag, int offset, int length, char* extBuf,
                                    int priority);
  bool HasPakFile(const rstl::string& filePath) const; // Guessed name
#else
  CBufferedDvdRequest* LoadResourceAsync(const SObjectTag& tag);
#endif
  CDvdRequest* LoadResourcePartAsync(const SObjectTag& tag, int offset, int length, char* extBuf);

  CInputStream* LoadNewResourceSync(const SObjectTag& tag, char* extBuf);
  CInputStream* LoadResourceFromMemorySync(const SObjectTag& tag, const void* extBuf);
#if RSTL_RETAIL_CORRUPTION
  ECompressionType LoadMemResourceSync(const SObjectTag& tag, char** extBuf, int* len,
                                       IAllocator::EHint hint = IAllocator::kHI_None);
#else
#if RSTL_KYOTO_RES_LOADER_NETWORK_ASSETS
  bool
#else
  void
#endif
  LoadMemResourceSync(const SObjectTag& tag, char** extBuf, int* len);
#endif
  CInputStream* LoadNewResourcePartSync(const SObjectTag& tag, int offset, int length,
                                        char* extBuf);

  const rstl::vector< CAssetId >* GetTagListForFile(const rstl::string& pak) const;
  void AddPakFileAsync(const rstl::string&, bool, bool);
  void RemovePakFile(const rstl::string&);

  CPakFile::TNameList GetResourceIdToNameList() const;
  // Guessed name
  const CPakFile::TNameList* GetNameListForFile(const rstl::string& filePath) const;
  bool ContainsResourceInAramPaks(const SObjectTag& tag) const; // Guessed name

  int GetPakCount() const;
  RSTL_ECHOES_CONST CPakFile* GetPakFile(int idx) const;
#if !RSTL_PRIME1
  CPakFile* GetPakFile(int idx);
  void KillLookahead(const CLookaheadRes* cache);
#endif

private:
#if RSTL_KYOTO_RES_LOADER_NETWORK_ASSETS
  // Guessed name
  static CDvdRequest* ReadNetworkFileToBuffer(const char* filename, char** buffer, int offset,
                                              int length);
#endif
// TODO: verify that this Prime/Echoes difference is real
#if !RSTL_PRIME1
  GroupCacheList::iterator FindGroupCache(const TLookaheadFile* file, uint offset, uint size);
#if RSTL_RETAIL_CORRUPTION
  GroupCacheList::iterator AddGroupCache(TLookaheadFile* file, uint offset, uint size,
                                         IAllocator::EHint hint);
#else
  GroupCacheList::iterator AddGroupCache(TLookaheadFile* file, uint offset, uint size);
#endif

  GroupCacheList mGroupCaches;
#endif
  PakList mAramList;
  PakList mPakLoadedList;
  PakList mPakLoadingList;
  PakList::iterator mCurPak;

  mutable CAssetId mCachedResId;
  mutable const ResInfo* mCachedResInfo;

  bool mForwardSeek;
#if RSTL_RETAIL_CORRUPTION
  mutable OSMutex mMutex;
#endif
};
#if !RSTL_PRIME1
CHECK_SIZEOF(CResLoader, RSTL_RETAIL_CORRUPTION ? 0x80 : RSTL_KYOTO_ASSET_ID_CLASS ? 0x78 : 0x70)
#endif

#endif // _CRESLOADER
