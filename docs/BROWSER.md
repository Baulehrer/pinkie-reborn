# Browser version

Open `Pinkie-Reborn.html` in a recent desktop browser. Choose your three Pinkie
ADF disks, import them, and click **Play**. Disk order and filenames do not matter.
The importer runs locally; disks are never uploaded. No original game files are
included in the HTML download.

Imported data and saved options are stored in this browser using IndexedDB.
Return to the same page address to reuse them. Clearing site data or using
private browsing can remove them. If storage is unavailable, session play still
works and the page reports the saving failure. **Retry saving** retries without
reimporting. **Return to start** saves before reloading the page.

[Save checkpoints and export/import](SAVEGAMES.md) work locally. The game pauses
when focus is lost and waits for you to resume.

Keyboard and gamepads use the same native input code. Click the game to focus it;
F1 opens options. The page's Fullscreen button uses the browser's fullscreen
request. Sound requires interaction. On-screen touch controls are not included.
Browser graphics use SDL's renderer and texture-based screen effects; the native
OpenGL 3.3 shader backend is not enabled in the browser build.

The HTML contains the runtime, font, and license notices. It needs no companion
JavaScript, WebAssembly, or game-data download. Direct `file://` startup is tested
in Chromium; browsers can apply different persistence policies to local files.
For a stable saved-data location, serve the file from the same local or hosted
web address each time.

## Building

Activate Emscripten **4.0.23**, then run:

```sh
python3 packaging/web/build.py --jobs 4
```

The output is `build/web/app/Pinkie-Reborn.html`. SDL3 and libopenmpt source
archives are checksum-locked in `packaging/dependencies.json`; FreeType and zlib
come from the pinned SDK's ports. The build needs CMake, Make, Python and the
SDK. It embeds only distributable fonts and license notices, never game assets.

The workflow builds and tests the HTML alongside the native packages. The
public browser smoke test uses Chromium and synthetic invalid ADFs:

```sh
NODE_PATH=/path/to/node_modules node tests/browser_check.cjs build/web/app/Pinkie-Reborn.html
```

It checks standalone startup, disk rejection and cleanup, persistence across
reload, direct local-file startup and unavailable storage. Optional private ADF
testing additionally checks real import, saved-data discovery, interactive
startup, non-silent audio and the options key. Original fixtures stay local.
