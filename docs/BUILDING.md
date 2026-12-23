# Building Pinkie Reborn

You need a C++20 compiler, CMake 3.20 or newer, SDL3 3.4 and libopenmpt.
The window, menus and picture filters come from the Reborn Kit. CMake finds it in a
`reborn-kit` folder beside this one, or downloads it.

```sh
cmake -S . -B build/public -DCMAKE_BUILD_TYPE=Release
cmake --build build/public --parallel 4
ctest --test-dir build/public --output-on-failure
```

These checks use synthetic data and need no original disks. On first launch,
the app offers to import your three ADF files. See [Importing disks](IMPORT.md).

For a release build, configure with `-DBUILD_TESTING=OFF`. Original data is never
installed unless explicitly enabled with `PINKIE_INSTALL_ASSETS` and an imported
`PINKIE_LOCAL_ASSETS` path. Leave this disabled for packages you distribute.

The optional `pinkie-import-corpus-check` and `pinkie-import-resources-check`
targets accept private disk collections and reference packs. They are excluded
from normal builds and do not run as part of public CI.

Packaging and platform status are described in [Release builds](RELEASE-BUILDS.md).
