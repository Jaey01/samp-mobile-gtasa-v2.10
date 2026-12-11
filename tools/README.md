# Build scripts and developer tools

**English | [ไทย](README.th.md) | [简体中文](README.zh-CN.md)**

Most people do not need to run the scripts in this folder by hand. For a normal build, use `build_tool.bat` in the repository root. The menu takes care of the common preparation and packaging steps.

This page is for anyone who needs to understand what the menu calls, run a script directly or investigate a build problem.

## Folder map

| Folder | What it is for |
|---|---|
| `tools/packaging/` | The build menu and scripts that create APKs and game-data ZIPs. |
| `tools/engine/` | Tools for extracting and inspecting the GTA:SA v2.10 runtime. |
| `tools/gamedata/` | Converts the required game and SA-MP files into the importable game-data package. |
| `tools/netcap/` | Small utilities for inspecting and replaying captured network traffic. |

Automated checks and tests live under `tests/`, not in this folder.

## Packaging scripts

| File | Purpose |
|---|---|
| `menu.py` | Runs the bilingual menu used by `build_tool.bat`. It checks the environment, helps configure `local.properties`, remembers the PC GTA:SA path and starts the selected task. |
| `build_bundled_apk.py` | Builds an APK with the selected game data embedded in its assets. The launcher extracts the data on first launch. |
| `build_split.py` | Builds a plain APK and a separate game-data ZIP. Use this when the app and data should be distributed or updated separately. |
| `pkgutil.py` | Shared helpers for paths, JDK detection, local configuration, test signing and Gradle calls. It is an internal module; use the menu or the two build scripts instead. |

Both build scripts accept the common options:

- `--edition lite|full|both` selects which game-data editions to build.
- `--rebuild` forces the game-data ZIP to be rebuilt.
- `--pc-samp <path>` points to the PC GTA:SA installation containing SA-MP 0.3.7 files. The scripts try common locations when this is omitted.

The normal output locations are:

```text
build/apk/          Finished APK files
build/app/          Gradle module output
build/gamedata/     Game-data ZIP files and cache
build/bundled-apk/  Temporary assets used for bundled APKs
dist/               Local input files and build configuration
```

The `dist/` folder is for local inputs such as `gtasa*.apk`, OBB files, optional fonts, the generated test keystore and the remembered packaging configuration. Do not commit proprietary game files or signing credentials.

## GTA:SA runtime tools

### `prepare_gtasa.py`

Extracts the runtime libraries and small APK assets needed by the Android build. It accepts GTA:SA Android v2.10 packages placed in `dist/`, or can extract from a connected device using `--from-adb`.

Useful options include:

- `--apk` to specify one or more APK paths.
- `--from-adb` to read from an installed game through ADB.
- `--libs-only` to refresh native libraries without redoing the other extracted assets.
- `--clean` to remove locally extracted proprietary files.

The extraction script also handles the Fastman92 patch found in some modified v2.10 packages. If the local runtime files are old, run extraction again before rebuilding.

### `gtasa_inspect.py`

A small offline inspection tool for the extracted `libGTASA.so` libraries. It can search for symbols, inspect PLT/GOT entries and scan cross-references. It is intended for local analysis, not for distributing extracted game binaries.

## Game-data builder

`tools/gamedata/build_gamedata.py` creates the ZIP that the launcher can import. It combines the required GTA:SA Android v2.10 data with the PC GTA:SA / SA-MP 0.3.7 files used by this project.

Example:

```bash
python tools/gamedata/build_gamedata.py --pc-samp "/path/to/GTA San Andreas"
```

Useful options:

- `--keep-audio` includes streamed audio for the full edition.
- `--out` chooses the output location.
- `--cjk-font` selects the font used for Chinese text.
- `--pc-samp` selects the PC game and SA-MP folder.

The builder needs Python 3.10+ and `numpy`.

## Network capture utilities

The files in `tools/netcap/` are used with the in-game `/netcap` capture feature:

- `ncapdump.cpp` reads a capture and prints a packet-by-packet summary.
- `ncapreplay.cpp` replays captures offline so the protocol parsing code can be checked.

These utilities are built with the native test project under `tests/native/`. That keeps them aligned with the current `Net/Proto/` implementation.

## A note about local files

The build process may create extracted game files, ZIPs, APKs, signing keys and local configuration. Those are working files, not source assets. Keep them on your machine and check `.gitignore` before adding anything under `dist/` or `build/`.

For the complete build walkthrough, start with the repository-root [README](../README.md). For the checks that run after a change, see [tests/README.md](../tests/README.md).

## Source credit

This working tree continues from the SA-MP Mobile code published at [siwode1/samp-mobile](https://github.com/siwode1/samp-mobile/). See the root [NOTICE](../NOTICE) for source history and third-party attributions.
