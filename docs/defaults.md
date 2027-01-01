# Privacy and security defaults

Lithium has no AI features, no Safe Browsing and no search suggestions, and the
browser itself does not connect to Google. Websites cannot easily recognize the
device by its fingerprint. Other privacy and security settings start with a
stricter value than in Chromium.

## How

| Part | Where |
| --- | --- |
| Settings with a fixed value | `src/lithium/browser/defaults/fixed_prefs.cc` |
| Stricter defaults that the user can change | `src/lithium/browser/defaults/default_prefs.cc`, `patches/defaults/privacy.patch` |
| Chromium features that are off or on | `src/lithium/browser/defaults/feature_overrides.cc` |
| Two calls to the files above, and hidden controls in the settings and the toolbar | `patches/defaults/fixed-settings.patch` |
| Google's messaging service, recognising Google's sites, Translate, the default search engine | `patches/defaults/google-services.patch` |
| Reading mode | `patches/defaults/reading-mode.patch` |
| Permission for the local network on macOS | `src/lithium/browser/mac`, `patches/defaults/local-network-mac.patch` |
| The address for searching with Google | `patches/defaults/google-search.patch` |
| The block on connections to Google | `src/lithium/network/google_blocker.cc`, called in the same patch |
| Fingerprint protection | `src/brave/third_party/blink/renderer/core/farbling`, `src/lithium/browser/defaults/fingerprint_protection.cc`, `patches/defaults/fingerprinting.patch` |

A fixed setting takes the place of what the user or an extension chose, in the
same way as a command line switch. Only policies of an organization come first.
A feature can still be turned on in `chrome://flags`.

Ungoogled-chromium removes the code of these services. Lithium switches them off
where Chromium already has a switch, because patches that remove code break with
nearly every new version.

## Stricter defaults

These start with another value than in Chromium. The user can change them, and a
choice made earlier in a profile stays.

| Setting | Lithium | Where to change it |
| --- | --- | --- |
| Third-party cookies | blocked, also between websites that belong together | Settings > Privacy and security > Third-party cookies |
| Do Not Track | sent | same page |
| Global Privacy Control | sent ("don't sell or share my data") | same page |
| WebRTC | reveals no IP addresses | same page, "IP addresses in WebRTC" |
| Always use secure connections | warns before a public website opens without encryption | Settings > Privacy and security > Security |
| Preload pages | off: no contact with a website before it is opened | Settings > Performance |
| Websites asking whether payment methods are saved | always get the same answer | Settings > Autofill and passwords > Payment methods |
| Local network | websites need permission to reach devices at home, also through WebRTC | `chrome://flags/#local-network-access-check` |
| Fingerprint protection | on | `chrome://flags/#fingerprint-protection` |

In `chrome://flags`, "Default" means that the value built into the browser is
used. For the last two rows that is "Enabled".

**WebRTC** is what websites use for calls. It is not switched off. It may only
use connections that don't reveal an address, which means TCP, through a server.
Most video calls work that way, sometimes with lower quality. Direct connections
between two people and some games don't. Choose "Show" if a call fails.

**Third-party cookies**: if signing in to a website through another one fails,
allow cookies for that website with the icon in the address bar.

## The local network on macOS

Two separate permissions protect devices at home, such as a router or a printer:

- **macOS** asks whether Lithium itself may use the local network. Lithium makes
  it ask at the first start: `src/lithium/browser/mac/local_network.cc`. The
  question can take some minutes to appear, and sometimes only comes at the
  next start. Afterwards, Lithium is meant to
  be listed in System Settings > Privacy & Security > Local Network. macOS has
  no way to add an app there by hand.
- **Lithium** asks for each public website that wants to reach such a device.
  `chrome://flags/#local-network-access-check` is about this one only.

macOS recognizes an app by its signature. Without an Apple Developer ID each
build has a new one, so the question comes again after an update. Several copies
of Lithium on the same Mac confuse the list: keep the one in Applications.
`tools/local_network_test.sh` checks this on a Mac.

## Extensions that talk to an app

Apps such as KeePassXC register themselves with each browser they know, by
putting a file into its directory, and they don't know Lithium. Lithium looks
into its own directory first, then into those of Chromium and Chrome:
`src/lithium/browser/extensions/native_messaging.cc`,
`patches/extensions/native-messaging.patch`. In KeePassXC, turn on "Chromium" or
"Google Chrome" under Settings > Browser Integration.

## Searching with Google

The address is `{google:baseURL}search?q=%s` and nothing else. Chromium adds
parameters that tell Google about the browser, the language, the way the search
was started and the suggestions that were shown.

The patch raises `kCurrentDataVersion`, so that existing profiles get the new
address. The number is that of Chromium followed by two digits. When Chromium
changes its number, use the new one and start again at `01`.

## New tabs

"New tabs open" in Settings > Appearance offers the new tab page, the homepage
and a blank page, like Brave. Brave replaces the page while it loads. Lithium
does it before, where Chromium handles the same choice made by an organization:
`src/lithium/browser/defaults/new_tab_page.cc`, `patches/ui/new-tab-page.patch`.
Incognito windows keep their own page.

## What is switched off

- **Safe Browsing**: no warnings about phishing sites, malware or dangerous
  downloads, and no check for leaked passwords.
- **Google Cloud Messaging**: websites cannot send push notifications while they
  are closed. Notifications of open pages work.
- **Google Host Detector**: Google's sites get no special treatment. Searching
  with Google and signing in to its websites work as usual.
- **Sign-in to the browser** and sync are off. They need keys from Google that
  Lithium does not have.
- **Google URL Tracker** and **Hotwording** no longer exist in Chromium.
- **Translate** and **reading mode** are gone.
- **Spelling check**: on Linux there is none, because the dictionaries come from
  Google. macOS checks the spelling by itself.
- **Components** are not downloaded or updated. Without Widevine, Netflix and
  other services with copy protection do not play. Lists of revoked
  certificates only change with a new version of Lithium.
- **Extensions** can be installed from the Chrome Web Store, but don't update by
  themselves. Install a newer version by removing and adding the extension.
- **Forms** are filled in from what the page says about its fields. No
  description of the form is sent to Google.
- **"Sign in with Google" prompts** that websites show by themselves are
  blocked, and so is the browser's version of them (FedCM). The button of the
  same name on login pages still works when it is clicked.
- **Search** uses DuckDuckGo. Another engine can be chosen in the settings. The
  new tab page is always the local one, not that of the search engine.

## The block on connections to Google

The network service refuses every request to Google's domains that comes from the
browser and not from a page, an extension or a download started on a page. It
catches what a switch missed and what a new version of Chromium adds. The only
exception is the icon of an extension that the user is about to install.

What websites load from Google themselves, such as fonts, videos, reCAPTCHA or
analytics, still loads. Blocking that is the work of an ad blocker, and many
sites would break. Google's own sites work when the user opens them.

## Fingerprint protection

It follows Brave's "farbling" at its standard level. Each website gets slightly
wrong answers, which differ between sites, containers, profiles and runs of the
browser, and stay the same in between:

| What a page can read | Answer |
| --- | --- |
| Canvas images | a few color values are off by one |
| Web Audio | the volume is off by less than 0.1 % |
| Number of processors, memory | a value from 4 up to the true one |
| Model of the graphics card (WebGL) | the same for everyone |

Not covered: the list of fonts, the size of the screen, WebGPU, and pixels read
directly with WebGL, which some sites need to be exact.

If a site has trouble with it, turn off "Fingerprint protection" in
`chrome://flags`.

## Checks after an update

1. Start with a new profile and `--log-net-log=<file>`, wait five minutes, and
   look for connections to Google. There should be none. Blocked requests don't
   show up.
2. Look for new AI features: address bar, new tab page, menus, settings.
3. Run `tools/tests/fingerprint.py`, `tools/tests/privacy.py` and
   `tools/tests/native_messaging.py`.
4. Install an extension from the Chrome Web Store.
