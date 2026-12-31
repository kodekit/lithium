// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_NETWORK_GOOGLE_BLOCKER_H_
#define LITHIUM_NETWORK_GOOGLE_BLOCKER_H_

namespace net {
struct MutableNetworkTrafficAnnotationTag;
}

namespace network {
struct ResourceRequest;
}

namespace lithium {

// Whether to refuse `request` because it goes to Google and nobody asked for
// it. That is so for
// - requests of the browser itself, as opposed to those of web pages,
//   extensions and downloads that were started from a page. The icon of an
//   extension that the user is about to install is let through;
// - the "Sign in with Google" prompt that websites show without a click.
bool ShouldBlockGoogleRequest(
    const network::ResourceRequest& request,
    const net::MutableNetworkTrafficAnnotationTag& purpose,
    bool is_from_browser_process);

}  // namespace lithium

#endif  // LITHIUM_NETWORK_GOOGLE_BLOCKER_H_
