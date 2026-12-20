#ifndef _DEBUGTOOLS_DEBUGSCRIPTFILTER
#define _DEBUGTOOLS_DEBUGSCRIPTFILTER

enum EDebugScriptOption {
  kDebugScriptLevel,
  kDebugScriptSender,
  kDebugScriptTarget,
  kDebugScriptType,
  kDebugScriptExcludeType,
  kDebugScriptState,
  kDebugScriptExcludeState,
  kDebugScriptFilterCount
};

template < class T, int N >
inline bool MatchesDebugScriptFilter(T value, const T (&choices)[N], int include, int exclude) {
  if (include && (include < 0 || include >= N || choices[include] != value))
    return false;
  return exclude == 0 || (exclude > 0 && exclude < N && choices[exclude] != value);
}

#endif
