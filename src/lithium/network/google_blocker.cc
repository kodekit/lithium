// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/network/google_blocker.h"

#include <string_view>

#include "base/strings/string_util.h"
#include "net/traffic_annotation/network_traffic_annotation.h"
#include "services/network/public/cpp/resource_request.h"
#include "services/network/public/mojom/fetch_api.mojom-shared.h"
#include "url/gurl.h"
#include "url/origin.h"
#include "url/scheme_host_port.h"

namespace lithium {

namespace {

// Each one stands for its subdomains too.
constexpr const char* kGoogleDomains[] = {
    "1e100.net",
    "android.com",
    "app-measurement.com",
    "chrome.com",
    "chromium.org",
    "crashlytics.com",
    "doubleclick.net",
    "ggpht.com",
    "gmail.com",
    "goo.gl",
    "google-analytics.com",
    "google.com",
    "googleadservices.com",
    "googleapis.com",
    "googlesource.com",
    "googlesyndication.com",
    "googletagmanager.com",
    "googleusercontent.com",
    "googlevideo.com",
    "googlezip.net",
    "gstatic.com",
    "gvt1.com",
    "gvt2.com",
    "gvt3.com",
    "withgoogle.com",
    "youtube.com",
    "ytimg.com",
};

// The label of the request in extensions/browser/webstore_install_helper.cc.
constexpr int32_t kExtensionIcon =
    net::internal::ComputeAnnotationHash("webstore_install_helper");

bool IsGoogle(const GURL& url) {
  for (const char* domain : kGoogleDomains) {
    if (url.DomainIs(domain)) {
      return true;
    }
  }
  return false;
}

// The parts of Google Identity Services that show the prompt. The button of
// the same name, which waits for a click, doesn't use them.
bool IsSignInPrompt(const GURL& url) {
  if (!url.DomainIs("accounts.google.com")) {
    return false;
  }
  const std::string_view path = url.path();
  return base::StartsWith(path, "/gsi/status") ||
         base::StartsWith(path, "/gsi/iframe/");
}

// Whether a page or an extension is behind `request`.
bool HasInitiator(const network::ResourceRequest& request) {
  // Some parts of the browser give an empty origin.
  return request.request_initiator &&
         request.request_initiator->GetTupleOrPrecursorTupleIfOpaque()
             .IsValid();
}

}  // namespace

bool ShouldBlockGoogleRequest(
    const network::ResourceRequest& request,
    const net::MutableNetworkTrafficAnnotationTag& purpose,
    bool is_from_browser_process) {
  if (!request.url.SchemeIsHTTPOrHTTPS()) {
    return false;
  }
  if (IsSignInPrompt(request.url)) {
    return true;
  }
  // Pages that the user opens are requested by the browser process as well.
  return is_from_browser_process && !HasInitiator(request) &&
         request.mode != network::mojom::RequestMode::kNavigate &&
         purpose.unique_id_hash_code != kExtensionIcon &&
         IsGoogle(request.url);
}

}  // namespace lithium
