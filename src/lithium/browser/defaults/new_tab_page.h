// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef LITHIUM_BROWSER_DEFAULTS_NEW_TAB_PAGE_H_
#define LITHIUM_BROWSER_DEFAULTS_NEW_TAB_PAGE_H_

class GURL;
class PrefRegistrySimple;

namespace content {
class BrowserContext;
}

namespace lithium {

// What a new tab shows. The values are stored in the profile. The choices are
// those of Brave.
enum class NewTabPage {
  kNewTabPage = 0,
  kHomepage = 1,
  kBlankPage = 2,
};

inline constexpr char kNewTabPagePref[] = "lithium.new_tab_page";

void RegisterNewTabPagePrefs(PrefRegistrySimple* registry);

// A handler for content::BrowserURLHandler. Replaces chrome://newtab with the
// homepage or a blank page if the user chose that. Incognito windows keep
// their own page.
bool HandleNewTabPage(GURL* url, content::BrowserContext* browser_context);

// The reverse handler, which selects what the address bar shows: the address of
// the homepage, and nothing for a blank page.
bool ReverseNewTabPage(GURL* url, content::BrowserContext* browser_context);

}  // namespace lithium

#endif  // LITHIUM_BROWSER_DEFAULTS_NEW_TAB_PAGE_H_
