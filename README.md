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
- Brightness − / + (also **L/R** hold)
- Target follows dock state: **Console** LCD (handheld, 0–100%) or **TV** output (docked)
- TV level is an absolute float (`0.00` ≈ stock, `+` brighter, `−` dimmer), step `0.05`, range about `-1.00`…`+2.00`
- If TV level is full black (`-1.00`), a small Atmosphere sysmodule restores stock `0.00` **after wake** (also when opening the overlay)
- Auto-brightness (handheld only)

## Install

1. Download [`QuickDeck-sdout.zip`](../../releases/latest) from Releases.
2. Extract to the **root** of the SD card (merge folders).
3. **Reboot once** so Atmosphere loads the sysmodule.
4. Open Ultrahand / Tesla → **QuickDeck**.

Layout on SD:

```
switch/.overlays/quickdeck.ovl
atmosphere/contents/00FF000071646BFF/exefs.nsp
atmosphere/contents/00FF000071646BFF/flags/boot2.flag
atmosphere/contents/00FF000071646BFF/toolbox.json
```

Requires Atmosphere + Ultrahand Overlay or Tesla Menu + `nx-ovlloader`.

## Build

With [devkitPro](https://devkitpro.org/) Docker:

```bash
docker run --rm -v "${PWD}:/src" -w /src devkitpro/devkita64:latest \
  bash -lc "git config --global --add safe.directory /src && make clean && make all && make release-zip"
```

Or locally with `DEVKITPRO` set: `make all`.

Output under `dist/` (and `QuickDeck-sdout.zip` via `make release-zip`): overlay + Atmosphere sysmodule `00FF000071646BFF` (post-wake TV failsafe; never touches VI during sleep).

Overlay depends on [libtesla](https://github.com/WerWolv/libtesla) under `overlay/libs/libtesla` (cloned by the overlay Makefile if missing).

## Store listing

See [docs/HB_APP_STORE.md](docs/HB_APP_STORE.md) for Homebrew App Store / Brewstore submission fields and assets.

## License

MIT - see [LICENSE](LICENSE).

## Credits

- Atmosphere, libnx, libtesla / Ultrahand
