#ifndef _CFILTEREDRANDOM
#define _CFILTEREDRANDOM

#include "rstl/reserved_vector.hpp"
#include "rstl/static_assert.hpp"
#include "rstl/types.h"
#include "rstl/vector.hpp"

class CRandom16;

class CFilteredRandomChance {
public:
  CFilteredRandomChance();
  bool Next(CRandom16& random, float probability);

private:
  bool mHistory[20]; // Guessed name
};
CHECK_SIZEOF(CFilteredRandomChance, 0x14)

class CFilteredRandomRange {
public:
  CFilteredRandomRange();
  virtual ~CFilteredRandomRange() {}
  virtual int __Next(CRandom16& random, int numChoices, int rejectedChoice);
  virtual int GetPercentChance(int numChoices, int choice) const;
  virtual int GetMaxRunLength(int numChoices, int choice) const;

  int Next(CRandom16& random, int numChoices);
  void SetMinRepeatLimit(int limit) { mMinRepeatLimit = limit; } // Guessed name

private:
  int mMinRepeatLimit;                           // Guessed name
  int mHistory[10];                              // Guessed name
  rstl::reserved_vector< int, 16 >* mCandidates; // Guessed name
};
CHECK_SIZEOF(CFilteredRandomRange, 0x34)

class CFilteredRandomWeightedRange : public CFilteredRandomRange {
public:
  CFilteredRandomWeightedRange(int count, const float* weights);
  ~CFilteredRandomWeightedRange() {}
  int __Next(CRandom16& random, int numChoices, int rejectedChoice);
  int GetPercentChance(int numChoices, int choice) const;

  int Next(CRandom16& random);
  void RecomputeTotalWeight();                                         // Guessed name
  const rstl::vector< float >& GetWeights() const { return mWeights; } // Guessed name

private:
  rstl::vector< float > mWeights;                        // Guessed name
  float mTotalWeight;                                    // Guessed name
  rstl::reserved_vector< float, 16 >* mCandidateWeights; // Guessed name
  float mRemainingWeight;                                // Guessed name
};
CHECK_SIZEOF(CFilteredRandomWeightedRange, 0x50)

class CFilteredRandomReal {
public:
  CFilteredRandomReal();
  float Next(CRandom16& random);

private:
  bool mRejected;                // Guessed name
  float mHistory[5];             // Guessed name
  CFilteredRandomRange mInteger; // Guessed name
};
CHECK_SIZEOF(CFilteredRandomReal, 0x4c)

#endif // _CFILTEREDRANDOM
