# What is switched off

Lithium has no AI features, no Safe Browsing and no search suggestions, and
leaves out services that talk to Google in the background.

## How

| Part | Where |
| --- | --- |
| Settings with a fixed value | `src/lithium/browser/defaults/fixed_prefs.cc` |
| Chromium features that are off | `src/lithium/browser/defaults/disabled_features.cc` |
| Two calls to the files above, and hidden controls in the settings and the toolbar | `patches/defaults/fixed-settings.patch` |
| Google's messaging service, recognising Google's sites | `patches/defaults/google-services.patch` |

A fixed setting takes the place of what the user or an extension chose, in the
same way as a command line switch. Only policies of an organization come first.
A feature can still be turned on in `chrome://flags`.

Ungoogled-chromium removes the code of these services. Lithium switches them off
where Chromium already has a switch, because patches that remove code break with
nearly every new version.

## What this means

- **Safe Browsing**: no warnings about phishing sites, malware or dangerous
  downloads, and no check for leaked passwords.
- **Google Cloud Messaging**: websites cannot send push notifications while they
  are closed. Notifications of open pages work.
- **Google Host Detector**: Google's sites get no special treatment. Searching
  with Google and signing in to its websites work as usual.
- **Sign-in to the browser** and sync are off. They need keys from Google that
  Lithium does not have.
- **Google URL Tracker** and **Hotwording** no longer exist in Chromium.
- **Translate** is off at first because it asks Google for its languages. It can
  be turned on in the settings.

## What still connects to Google

- Updates of components and extensions. The components include Widevine, which
  Netflix and others need, and lists of revoked certificates.
- Dictionaries for the spelling check, once per language.
- The Chrome Web Store, and Google as the search engine, when used.

## Checks after an update

1. Start with a new profile and `--log-net-log=<file>`, wait five minutes, and
   look for connections that are not in the list above.
2. Look for new AI features: address bar, new tab page, menus, settings.
