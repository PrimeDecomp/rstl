#ifndef _DEBUGTOOLS_DEBUGSTREAMING
#define _DEBUGTOOLS_DEBUGSTREAMING

#include "Kyoto/CResFactory.hpp"
#include "Kyoto/CToken.hpp"
#include "rstl/vector.hpp"
#include <stdio.h>
#include <string.h>

inline const char* GetDebugStreamingMode(int mode) {
  static const char* names[] = {
      "Off", "Token Counts", "Token Sizes(Slow)", "Counts + xtraCPU", "Sizes + xtraCPU"};
  return mode >= 0 && mode < 5 ? names[mode] : names[0];
}

inline const char* GetDebugAreaChain(int chain) {
  static const char* names[] = {"ToDeallocate", "Deallocated", "Loading", "Alive", "AliveJudgement"};
  return chain >= 0 && chain < 5 ? names[chain] : "Invalid";
}

struct SDebugStreamingStats {
  uint mTokens;
  uint mLoaded;
  uint mLocked;
  uint mLoadedBytes;
  uint mTotalBytes;
  bool mSizes;

  explicit SDebugStreamingStats(int mode)
  : mTokens(0), mLoaded(0), mLocked(0), mLoadedBytes(0), mTotalBytes(0),
    mSizes(mode == 2 || mode == 4) {}

  void AddResource(CResFactory* factory, const SObjectTag& tag, bool loaded) {
    if (!mSizes || !factory || !factory->CanBuild(tag))
      return;
    const uint bytes = factory->ResourceSize(tag);
    mTotalBytes += bytes;
    if (loaded)
      mLoadedBytes += bytes;
  }

  void AddTokens(CResFactory* factory, const rstl::vector< CToken >& tokens) {
    for (int i = 0; i < tokens.size(); ++i) {
      const CToken& token = tokens[i];
      if (!token.HasReference())
        continue;
      ++mTokens;
      const bool loaded = token.IsLoaded();
      if (loaded)
        ++mLoaded;
      if (token.IsLocked())
        ++mLocked;
      if (mSizes)
        AddResource(factory, token.GetTag(), loaded);
    }
  }

  void Format(char* text, int id, const char* name, int chain, bool current, bool visible) const {
    char shortName[12];
    const size_t length = strlen(name);
    if (length > 11)
      sprintf(shortName, "%.5s.%.5s", name, name + length - 5);
    else
      sprintf(shortName, "%11.11s", name);

    char progress[64];
    if (mSizes)
      sprintf(progress, "%u left %u/%u KiB", mTokens - mLoaded, mLoadedBytes >> 10, mTotalBytes >> 10);
    else
      sprintf(progress, "%u/%u loaded %u locked", mLoaded, mTokens, mLocked);
    sprintf(text, "%s %2d:%s %s %s %s", current ? "THIS" : "Area", id, shortName,
            GetDebugAreaChain(chain), visible ? "Visible" : "Occlude", progress);
  }
};

#endif
