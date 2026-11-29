# Native release builds

The prepared GitHub Actions workflow is
[Native release builds](../.github/workflows/native-builds.yml). It builds:

- `Pinkie-Reborn-linux-x86_64.AppImage`
- `Pinkie-Reborn-linux-x86_64.tar.xz`
- `Pinkie-Reborn-linux-arm64-preview.tar.gz`
- `Pinkie-Reborn-windows-x86_64-portable.zip`
- `Pinkie-Reborn-windows-x86_64-setup.exe`
- `SHA256SUMS`

The standalone browser HTML is **not** generated yet. It needs the WebAssembly
port and browser-specific import/persistence implementation.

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
can prepare an **unpublished prerelease draft**. The tag must match the CMake
version. An existing published release is refused; the workflow never publishes
a release. The draft step waits for both Linux architectures and Windows to pass.

## Verification status

Locally verified on Linux: atomic settings/output replacement, Unicode paths,
public import tests, installed-runtime/CLI checks, data-free portable archive and
AppImage construction. Both package forms started the imported ending scene and
replaced JSON/PPM outputs in a directory containing spaces and Unicode characters.
The workflow passed Actionlint validation.

Windows compilation/runtime, Windows installer execution and ARM64 compilation
are **not yet verified**: their actual GitHub jobs still need to run after the
repository's publication audit and push. The locally built Linux test packages
use the host's libraries; they do not replace the pending Ubuntu-baseline CI build.
RNX graphics support remains a separate game-compatibility gap.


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
