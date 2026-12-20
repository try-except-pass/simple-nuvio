# Nuvio for LG webOS

An unofficial Nuvio client for LG TVs, built for webOS 3. Not affiliated with NuvioMedia.
It uses your Nuvio account and add-ons.

## Install

With the Homebrew Channel, add this repository in the Channel's settings:

```
https://github.com/try-except-pass/simple-nuvio/releases/latest/download/repo.json
```

Or download the `.ipk` from the [latest release](https://github.com/try-except-pass/simple-nuvio/releases/latest)
and install it the way you usually do. Without root, keep the TV's Developer Mode session renewed,
or webOS removes the app.

## Updates

When a newer release is out, the app shows a card on Home. You can also check under
Settings › Account and about.

## Video and audio

- HDR10 goes to the TV's own player as HDR; the app does not convert it to SDR.
- Dolby Vision in MKV is off. Dolby Vision in MP4 depends on the TV.
- DTS is not converted on webOS 3 and 4. It plays only if the TV itself supports it.

## Credits and licence

GPL-3.0, see [LICENSE](LICENSE). A fork of [iqui27/nuvio-native-legacy](https://github.com/iqui27/nuvio-native-legacy).
Nuvio, its logo and wordmark belong to their authors; the GPL covers the code, not the name or branding.

- Settings icons: [Lucide](https://lucide.dev), ISC licence.
- DTS conversion uses [FFmpeg](https://ffmpeg.org/) libraries under LGPL 2.1 or later (`tools/build-dts-ffmpeg.sh`
  records the source; the licence ships inside the package).
- Artwork fetched while running (TMDB, Trakt, Apple TV, add-ons) belongs to its owners.
