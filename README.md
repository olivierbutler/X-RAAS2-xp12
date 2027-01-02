# X-RAAS 2

This is a simulation of the Honeywell Runway Awareness and Advisory System
(RAAS) for the X-Plane 11 and X-Plane 12 flight simulator by Laminar Research.
To get the latest release, see:

* https://github.com/olivierbutler/X-RAAS2-xp12/releases

## Documentation

The installation `.zip` package includes full formatted PDF manuals and searchable in-sim Markdown manuals:

- **User Manual:** [Documentation/UserManual.pdf](Documentation/UserManual.pdf) (source: [Documentation/md/UserManual.md](Documentation/md/UserManual.md))
- **Avionics Integration Guide:** [Documentation/AvionicsIntegrationGuide.pdf](Documentation/AvionicsIntegrationGuide.pdf) (source: [Documentation/md/AvionicsIntegrationGuide.md](Documentation/md/AvionicsIntegrationGuide.md))

Inside X-Plane, open either document live (in 2D, Pop-Out, or VR) via **Plugins > X-RAAS > View Documentation**, or click **User Manual** directly in the X-RAAS Configuration window. Refer to `COPYING` for the license.

## Modernized UI & X-Plane 12 Panel Graphics

X-RAAS 2 uses **ImgWindow v2** + **ImGee** (`ImGui v1.92.8`) with native **X-Plane 12 Panel Graphics** rendering (automatically falling back to OpenGL on X-Plane 11 and earlier XP12 runtimes via `DynaXPLM`):

- **Modern 3-tab Configuration window:** Zero-scrollbar 2-column layout with mouse-wheel sliders/drags and one-click factory reset/undo, grouped **Speech** panel with live unsaved audio preview, font browser (`data/fonts/`), zoom (`Cmd`/`Ctrl` + mouse wheel), light/dark themes, Glass transparency/tint, OS pop-out windows, and VR support.
- **Configuration Scope management:** Color-coded **Airline**, **Aircraft**, and **Global** save/reset buttons, per-scope **`(i)` Reset Preview** diff cards showing exactly what will change before deleting a `.cfg` file, and scope-specific Save/Reset confirmation toasts.
- **Panel Graphics Toast alerts:** 2D screen visual alerts and startup/status banners render natively on Panel Graphics via `ImgToastWindow` (while 3D cockpit `panel.png` ND overlays remain on OpenGL where required by X-Plane's SDK).

## Building X-RAAS 2

### Recommended: GitHub Actions 3-OS CI & Unified CMake (Official Releases)

Official release bundles are built and packaged automatically via **GitHub Actions** (`.github/workflows/build.yml`), which compiles universal macOS (`x86_64` + `arm64`), Linux (`x86_64`), and Windows (`x86_64`) binaries using unified CMake, generates and verifies both companion PDF manuals (`UserManual.pdf` and `AvionicsIntegrationGuide.pdf`), and uploads a ready-to-install `X-RAAS2_V<version>.zip` artifact.

For local CMake builds (macOS, Linux, or Windows cross-compile):

```bash
git clone --recursive https://github.com/olivierbutler/X-RAAS2-xp12.git
cmake -S X-RAAS2-xp12 -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Pass `-DXRAAS_EMBED=ON` to build an aircraft-embedded variant. CMake automatically initializes the `src/ImgWindow` and nested `ImGee` submodules if a checkout was cloned without `--recursive`, and expects a matching sibling checkout of `libacfutils`.

### Versioning & Releases

Plugin versions (`XRAAS2_BUILD_VERSION`), PDF headers, and release `.zip` filenames are stamped automatically at build time from the latest git tag via `git describe --abbrev=0 --tags`.

- **Branch / PR pushes** produce test `.zip` artifacts stamped with the most recent existing tag.
- **Official releases & hotfixes:** Create and push a new git tag on the tested commit (for example `git tag v2.9 && git push origin v2.9`, or draft a new release tag in the GitHub UI). Pushing the tag automatically triggers the 3-OS GitHub Actions workflow to build and package `X-RAAS2_V2.9.zip` cleanly.

### Legacy Local Scripts & Docker (Deprecated for Official Releases)

> **Deprecated for official releases:** The legacy shell scripts (`build_release`, `build_xpl.sh`, `install_xplane.sh`) and Docker workflow (`Dockerfile.win-lin` / `README-docker.md`) are retained for local development, debugging, and embedded testing only. Always use GitHub Actions CI (or unified CMake) for official release builds so all submodules, Panel Graphics flags, and generated PDF/Markdown manuals stay in sync.

For reference on the legacy scripts:
- `./build_release [-f] [-e]` -- legacy local multi-platform packaging script (`-f` invokes Docker on macOS; `-e` builds an aircraft-embedded variant).
- `./build_xpl.sh [-f] [-e]` -- builds only the `.xpl` binaries locally.
- `./install_xplane.sh` -- copies local `.xpl` outputs to `XPLANE_PLUGIN_DIR`.

## Credits & Modernization

- **Original Author:** Sašo Kiselkov (`@skiselkov`) -- https://github.com/skiselkov/X-RAAS2
- **X-Plane 12 Maintainer:** Olivier Butler (`@olivierbutler`) -- https://github.com/olivierbutler/X-RAAS2-xp12
- **UI Modernization, Panel Graphics & Build Infrastructure:** Steven L. Goldberg (`@slgoldberg`) -- X-Plane 12 Panel Graphics migration via [ImgWindow v2](https://github.com/slgoldberg/ImgWindow), [ImGee](https://github.com/slgoldberg/ImGee), and [DynaXPLM](https://github.com/slgoldberg/DynaXPLM) (`ImGui v1.92.8`), Panel Graphics toast & 2D ND alert overlay, redesigned Configuration UI with live audio previews & per-scope Reset Preview diff cards, LaTeX-to-Markdown dual-target in-sim manuals & PDF pipeline, and unified CMake + 3-OS GitHub Actions CI.

## Disclaimer

X-RAAS is *NOT* meant for flight training or use in real avionics. Its
performance can seriously deviate from the real world system, so *DO NOT*
rely on it for anything critical. It was created solely for entertainment
use. This project has *no* ties to Honeywell or Laminar Research.
