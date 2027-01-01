// Copyright 2027 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/mac/local_network.h"

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include <tuple>

#include "base/files/scoped_file.h"
#include "base/functional/bind.h"
#include "base/posix/eintr_wrapper.h"
#include "base/task/thread_pool.h"

namespace lithium {

namespace {

constexpr uint16_t kDiscardPort = 9;

// Connects a UDP socket to a made-up neighbor on each network, which is the way
// that Apple describes in its technical note TN3179. Connecting a UDP socket
// only selects the address and the interface.
void ConnectToNeighbors() {
  ifaddrs* interfaces = nullptr;
  if (getifaddrs(&interfaces) != 0) {
    return;
  }
  for (const ifaddrs* i = interfaces; i; i = i->ifa_next) {
    if (!(i->ifa_flags & IFF_BROADCAST) || !i->ifa_addr ||
        i->ifa_addr->sa_family != AF_INET6) {
      continue;
    }
    sockaddr_in6 address = *reinterpret_cast<const sockaddr_in6*>(i->ifa_addr);
    if (!IN6_IS_ADDR_LINKLOCAL(&address.sin6_addr)) {
      continue;
    }
    address.sin6_port = htons(kDiscardPort);
    address.sin6_addr.s6_addr[15] ^= 1;
    base::ScopedFD socket_fd(socket(AF_INET6, SOCK_DGRAM, 0));
    if (socket_fd.is_valid()) {
      std::ignore =
          HANDLE_EINTR(connect(socket_fd.get(),
                               reinterpret_cast<const sockaddr*>(&address),
                               sizeof(address)));
    }
  }
  freeifaddrs(interfaces);
}

}  // namespace

void RequestLocalNetworkAccess() {
  base::ThreadPool::PostTask(
      FROM_HERE,
      {base::MayBlock(), base::TaskPriority::USER_VISIBLE,
       base::TaskShutdownBehavior::CONTINUE_ON_SHUTDOWN},
      base::BindOnce(&ConnectToNeighbors));
}

}  // namespace lithium
