// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/defaults/new_tab_page.h"

#include "base/strings/escape.h"
#include "base/strings/strcat.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/common/pref_names.h"
#include "chrome/common/webui_url_constants.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"
#include "components/strings/grit/components_strings.h"
#include "content/public/common/url_constants.h"
#include "ui/base/l10n/l10n_util.h"
#include "url/gurl.h"

namespace lithium {

namespace {

// Unlike about:blank, this has a title and follows the dark mode.
GURL BlankPage() {
  return GURL(base::StrCat(
      {"data:text/html;charset=utf-8,",
       base::EscapeQueryParamValue(
           base::StrCat({"<meta name=color-scheme content='light dark'><title>",
                         base::EscapeForHTML(
                             l10n_util::GetStringUTF8(IDS_NEW_TAB_TITLE)),
                         "</title>"}),
           /*use_plus=*/false)}));
}

}  // namespace

void RegisterNewTabPagePrefs(PrefRegistrySimple* registry) {
  registry->RegisterIntegerPref(kNewTabPagePref,
                                static_cast<int>(NewTabPage::kNewTabPage));
}

bool HandleNewTabPage(GURL* url, content::BrowserContext* browser_context) {
  if (!url->SchemeIs(content::kChromeUIScheme) ||
      url->host() != chrome::kChromeUINewTabHost) {
    return false;
  }
  Profile* const profile = Profile::FromBrowserContext(browser_context);
  if (profile->IsOffTheRecord()) {
    return false;
  }

  const PrefService* const prefs = profile->GetPrefs();
  switch (static_cast<NewTabPage>(prefs->GetInteger(kNewTabPagePref))) {
    case NewTabPage::kHomepage: {
      const GURL homepage(prefs->GetString(prefs::kHomePage));
      // The homepage can be the new tab page itself.
      if (!homepage.is_valid() ||
          (homepage.SchemeIs(content::kChromeUIScheme) &&
           homepage.host() == chrome::kChromeUINewTabHost)) {
        return false;
      }
      *url = homepage;
      return true;
    }
    case NewTabPage::kBlankPage:
      *url = BlankPage();
      return true;
    case NewTabPage::kNewTabPage:
      break;
  }
  return false;
}

bool ReverseNewTabPage(GURL* url, content::BrowserContext* browser_context) {
  if (*url == BlankPage()) {
    *url = GURL(chrome::kChromeUINewTabURL);
  }
  return true;
}

}  // namespace lithium
