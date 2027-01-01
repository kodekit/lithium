// Copyright 2026 The Lithium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "lithium/browser/defaults/new_tab_page.h"

#include "chrome/browser/profiles/profile.h"
#include "chrome/common/pref_names.h"
#include "chrome/common/webui_url_constants.h"
#include "components/prefs/pref_registry_simple.h"
#include "components/prefs/pref_service.h"
#include "content/public/common/url_constants.h"
#include "url/gurl.h"
#include "url/url_constants.h"

namespace lithium {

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
      *url = GURL(url::kAboutBlankURL);
      return true;
    case NewTabPage::kNewTabPage:
      break;
  }
  return false;
}

}  // namespace lithium
