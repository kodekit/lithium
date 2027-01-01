// Copyright 2027 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_MAC_LOCAL_NETWORK_H_
#define LITHIUM_BROWSER_MAC_LOCAL_NETWORK_H_

namespace lithium {

// Makes macOS ask whether the app may use the local network, unless the user
// has answered before, and list it in System Settings > Privacy & Security >
// Local Network. Sends nothing.
//
// Without this, the first use is in the network service, which is a helper app
// of its own, and macOS may not ask then: pages of devices at home just keep
// loading. Ask only once per start. In tests, macOS took one to five minutes to
// show the question, and a second request led to none at all.
void RequestLocalNetworkAccess();

}  // namespace lithium

#endif  // LITHIUM_BROWSER_MAC_LOCAL_NETWORK_H_
