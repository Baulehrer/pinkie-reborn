# Native release builds

The prepared GitHub Actions workflow is
[Native release builds](../.github/workflows/native-builds.yml). It builds:

- `Pinkie-Reborn-linux-x86_64.AppImage`
- `Pinkie-Reborn-linux-x86_64.tar.xz`
- `Pinkie-Reborn-linux-arm64-preview.tar.gz`
- `Pinkie-Reborn-windows-x86_64-portable.zip`
- `Pinkie-Reborn-windows-x86_64-setup.exe`
- `Pinkie-Reborn.html`
- `SHA256SUMS`

The standalone [browser version](BROWSER.md) uses WebAssembly, local ADF import
and browser persistence. The workflow includes it in `SHA256SUMS`.

## Build and package rules

Linux uses Ubuntu 22.04 runners and checksum-locked SDL3 source. ARM uses a native
ARM64 runner. Windows uses MSYS2 UCRT64 packages, compiles the app as a GUI program,
and collects its runtime DLL dependencies recursively. Its packaged executables
are smoke-tested with the MSYS2 directories removed from PATH. Source references:
[MSYS2 CI](https://www.msys2.org/docs/ci/),
[GitHub runner labels](https://docs.github.com/en/actions/reference/runners/github-hosted-runners).
Windows package versions are retained as a CI artifact; bundled library names
and third-party license notices are included in the packages.

Release builds set `BUILD_TESTING=OFF` and `PINKIE_INSTALL_ASSETS=OFF`, so they have
no development game-data fallback. Package auditing rejects disk images,
extracted game resources and private working directories. Public CI uses only
synthetic tests; original game disks and reference asset packs remain local.

Linux launchers set the bundled-library path. System C runtime and graphics-driver
loaders are kept outside the bundle. The AppImage tool and runtime downloads are
checksum-locked; changed upstream files fail the build until deliberately reviewed.
The Windows installer needs no administrator rights, records its application
version, and removes only its own shipped files during uninstall. Imported game
data is stored separately and is preserved.

## Unpublished draft

Push/PR runs build artifacts only. A manual workflow run with `create_draft=true`
can prepare an **unpublished release draft**. The tag must match the CMake
version; tags with a suffix are marked as prereleases. An existing published release is refused; the workflow never publishes
a release. The draft step waits for both Linux architectures, Windows and the browser to pass.

## Verification status

[CI run 47306520917](https://github.com/Baulehrer/pinkie-reborn/actions/runs/47306520917)
passed on 4 December 2026 for Linux x86_64, native Linux ARM64 and Windows x86_64.
All 28 public checks passed on each platform. The five native release files and standalone browser HTML were
built, their packaged command-line startup checks passed, and `SHA256SUMS` was
generated. The downloaded files were independently checked against those hashes;
the archives were checked for original game data and the expected architectures.

On Linux, the production build also passed the installed-runtime check. The
portable archive and AppImage started with privately imported data after
relocation into a Unicode path. Short scene checks covered two worlds, a boss
and the ending; automatic saved-import discovery and output replacement passed.
The earlier Ubuntu CI archive also rendered a world in an isolated X11 window.
The refreshed archive passes a fresh RNX import and short scene starts; its
imported sample buffer is byte-identical to the RNX source samples. The refreshed
AppImage also starts a RNX world using the saved import.
The workflow passed Actionlint validation.

The RNX extension and widescreen preview pass all 24 public checks on all three CI platforms, complete
conversion for all 22 private disk variants, and four targeted ASan/UBSan checks.
The original 143-file reference remains byte-identical; 36,000 original sound
states also pass their regression comparison. The graphical RNX import,
saved-import discovery and short world/boss/ending starts were exercised locally.
The Windows CI job passes silent installation, executable startup and
uninstallation in a Unicode path while preserving unrelated files and saved data.
The browser build passes Chromium checks in CI for standalone startup, import
errors, IndexedDB persistence and unavailable storage. Private checks additionally
verify original/RNX import, non-silent audio, mouse selection and C++ options
saving across reload. All 143 resources match their native references for both
editions. No final release has been published.

The public project tree contains no legacy analysis corpus or reference fixtures.
Those remain in a separate private development archive. The default CTest suite
covers import validation, original-data bounds, menus, settings, display changes,
screen effects, packaging exclusions and command-line startup without game disks.

Current local verification commands:

```sh
cmake --build build/public --parallel 4
ctest --test-dir build/public --output-on-failure
actionlint .github/workflows/native-builds.yml
```

The native importer produces 143 runtime files. Against the private original
reference, the previous 142 resources remain byte-identical; the additional
`s1/engine.bin` contains the linked original data bank. HUD, map motion, boss art,
egg poses and hatchling tables are loaded from that bank rather than embedded
as original data bytes in the public program.

Optional [widescreen](WIDESCREEN.md) has been checked with both original and RNX
imports: 3,520 matching recorded simulation ticks, tile coverage at left/middle/
right map positions, and live browser menu switching. The downloaded CI archive,
AppImage and HTML also pass targeted widescreen checks.

Boss widescreen also passes three targeted ASan/UBSan checks. All five original-
format boss screenshots remain byte-identical to the preceding CI release.
The downloaded CI browser HTML passes audio, live widescreen switching and
persistence checks in each of the five boss arenas.

The vehicle-coasting regression covers original slope acceleration without extra
drag in both travel directions, held controls, flat ground and ice drag. An
unmodified 68000 reference matches 2,400 pre-fix native motion states in a
synthetic valley; the added ramp friction has therefore been reverted. Browser
checks run at 190% display scaling and reject collapsed canvas layout.

Restoring original ramp coasting also passes the archived private vehicle
references: 4,096 charged-jump helper cases, 4,096 vehicle-motion ticks, 640 water
entry states and 30,720 watercraft ticks. No original fixtures are bundled.

Portable progress checkpoints pass all 28 public checks on the three native
platforms, including save import/export in Unicode paths and rejection of damaged
files without losing existing progress. Local original/RNX checks restore campaign,
score, lives, upgrades, parked vehicle and RNG, then match 160 resumed ticks.
The downloaded CI browser HTML also passes automatic checkpoint persistence,
main-menu Continue, portable save exchange and explicit resume after focus loss.

The three adventure slots preserve legacy saves in Slot 1. The public comfort
check covers slot isolation, persistent selection, backup exchange, invalid imports
and failed backup writes, egg counts and keyboard/gamepad help. Private browser
checks exercise menu backup restoration, starting Slot 2 without changing Slot 1,
the optional overview on an original RNX map, and the pause-menu help. Current
screenshots are linked from [Save and continue](SAVEGAMES.md).

Version 1.0.0 is built from commit `92b5dfc`. The Linux package reports
`Pinkie Reborn 1.0.0`; installer and executable version metadata use the same
CMake version. The v1.0.0 release draft contains the five native packages,
standalone browser HTML and matching `SHA256SUMS`. It remains unpublished.
