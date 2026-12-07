# Homebrew App Store / Brewstore submission

## Primary: Homebrew App Store (ForTheUsers)

Submit at: https://submit.fortheusers.org/

| Field | Value |
| --- | --- |
| **Console** | Switch |
| **App title** | QuickDeck |
| **Author** | manihunny |
| **Category** | Misc |
| **Contact** | GitHub @manihunny |
| **Version** | 1.0 |
| **Licence** | MIT |
| **App URL** | https://github.com/manihunny/QuickDeck |
| **Short description** | Quick Wi-Fi / BT / NFC / brightness |
| **Changelog** | Initial public release: Wi-Fi, Bluetooth, NFC toggles and brightness controls. |

### Detailed description

```
QuickDeck is an Ultrahand/Tesla overlay for quick system settings on Nintendo Switch.

Features:
- Wi-Fi, Bluetooth, and NFC toggles (hardware-confirmed state)
- Brightness − / + in 10% steps
- Auto-brightness toggle

Requires Atmosphere and Ultrahand Overlay or Tesla Menu + nx-ovlloader. UI: English and Russian (follows Ultrahand language).
```

### AI disclosure

```
Parts of the project were developed with AI coding assistance; all behavior was tested on hardware.
```

### Images

Upload from `docs/store/`:

| Asset | File | Size |
| --- | --- | --- |
| Banner | `banner-848x208.png` | 848 × 208 |
| Icon | `icon-256x150.png` | 256 × 150 |

Extra screenshots for README / PR: `screenshot-1.jpg`, `screenshot-2.jpg`.

After listing, new GitHub Releases (`v1.0`, `v1.1`, …) are usually picked up for store updates.

## Brewstore (Sphaira / Switch 2 catalog)

PR to https://github.com/HerXayah/brewstore-repo with `packages/quickdeck/manifest.json` (see `docs/brewstore/manifest.json` in this repo).

Release asset must be `QuickDeck-sdout.zip` extracting to SD root (`target`: `sdmc:/`).

## Other discovery channels (optional)

| Place | Why | How |
| --- | --- | --- |
| **GBAtemp** | Main Switch homebrew audience | New topic under Homebrew RELEASE |
| **GameBrew** | Searchable wiki catalog | Request / contribute wiki page linking GitHub releases |
| **GitHub Releases** | Canonical download | Already required for HB App Store / Brewstore |
