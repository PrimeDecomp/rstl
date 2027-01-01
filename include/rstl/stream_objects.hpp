#ifndef _RSTL_STREAM_OBJECTS
#define _RSTL_STREAM_OBJECTS

#include "Kyoto/Streams/COutputStream.hpp"

#include "rstl/reserved_vector.hpp"

namespace rstl {

template < typename Iter >
inline void StreamObjects(COutputStream& out, const Iter& begin, const Iter& end, int) {
#if RSTL_PRIME1
  for (Iter iter = begin; iter != end; ++iter) {
#else
  Iter iterEnd = end;
  for (Iter iter = begin; iter != iterEnd; ++iter) {
#endif
    out.Put(*iter);
  }
}

template < typename T, int N >
inline void reserved_vector< T, N >::PutTo(COutputStream& out) const {
  const int count = size();
  out.Put(count);
#if RSTL_PRIME1
  const const_iterator last = end();
  StreamObjects(out, begin(), last, count);
#else
  StreamObjects(out, begin(), end(), count);
#endif
}

} // namespace rstl

#endif // _RSTL_STREAM_OBJECTS
