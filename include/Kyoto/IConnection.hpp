#ifndef _ICONNECTION
#define _ICONNECTION

#include "rstl/RstlVersions.h"

// Guessed name
class IConnection {
public:
  virtual ~IConnection() = 0;
  // Guessed name
  virtual void Detach() = 0;
};

inline IConnection::~IConnection() {}

// Guessed name
template < typename Owner, typename Key >
class TConnection : public IConnection {
public:
  typedef void (Owner::*DisconnectFn)(Key);

#if RSTL_RETAIL_CORRUPTION
  TConnection(Key key, Owner* owner) : mKey(key), mOwner(owner) {}
#else
  TConnection(Key key, Owner* owner, DisconnectFn disconnect)
  : mKey(key), mOwner(owner), mDisconnect(disconnect) {}
#endif
  void Detach() { mOwner = nullptr; }
  ~TConnection() {
    if (mOwner != nullptr) {
#if RSTL_RETAIL_CORRUPTION
      mOwner->Disconnect(mKey);
#else
      (mOwner->*mDisconnect)(mKey);
#endif
    }
  }

  void SetKey(Key key) { mKey = key; }

private:
  Key mKey;
  Owner* mOwner;
#if !RSTL_RETAIL_CORRUPTION
  DisconnectFn mDisconnect;
#endif
};

#endif
