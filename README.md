# QuickDeck

**Quick system settings overlay** for Nintendo Switch (Ultrahand / Tesla).

Toggle Wi-Fi, Bluetooth, NFC, and screen brightness without leaving your game.

UI language follows Ultrahand (**English** / **Russian**).

<p align="center">
  <img src="docs/store/screenshot-1.jpg" alt="QuickDeck connectivity" width="640">
</p>

<p align="center">
  <img src="docs/store/screenshot-2.jpg" alt="QuickDeck display" width="640">
</p>

## Features

### Connectivity
- Wi-Fi
- Bluetooth
- NFC

Statuses and toggles follow confirmed hardware state (no optimistic UI flip).

### Display
- Brightness − / + (10% steps)
- Auto-brightness

## Install

1. Download [`QuickDeck-sdout.zip`](../../releases/latest) from Releases.
2. Extract to the **root** of the SD card (merge folders).
3. Open Ultrahand / Tesla → **QuickDeck**.

Layout on SD:

```
switch/.overlays/quickdeck.ovl
```

Requires Atmosphere + Ultrahand Overlay or Tesla Menu + `nx-ovlloader`.

## Build

With [devkitPro](https://devkitpro.org/) Docker:

```bash
docker run --rm -v "${PWD}:/src" -w /src devkitpro/devkita64:latest \
  bash -lc "git config --global --add safe.directory /src && make clean && make all && make release-zip"
```

Or locally with `DEVKITPRO` set: `make all`.

Output: `dist/switch/.overlays/quickdeck.ovl` (and `QuickDeck-sdout.zip` via `make release-zip`).

Overlay depends on [libtesla](https://github.com/WerWolv/libtesla) under `overlay/libs/libtesla` (cloned by the overlay Makefile if missing).

## Store listing

See [docs/HB_APP_STORE.md](docs/HB_APP_STORE.md) for Homebrew App Store / Brewstore submission fields and assets.

## License

MIT - see [LICENSE](LICENSE).

## Credits

- Atmosphere, libnx, libtesla / Ultrahand
