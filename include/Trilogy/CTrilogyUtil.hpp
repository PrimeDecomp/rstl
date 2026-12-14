#ifndef _CTRILOGYUTIL
#define _CTRILOGYUTIL

class CTrilogyUtil {
public:
  // Guessed names, from the original executable-presence checks.
  enum EGameType { kGT_Prime1, kGT_Prime2, kGT_Trilogy };
  static EGameType GetGameType();
  static void LaunchFrontEnd();

private:
  static void LaunchGame(const char* path, bool frontEnd); // Guessed name.
};

#endif // _CTRILOGYUTIL
