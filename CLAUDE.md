# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

RA5 is a C++ GUI app that emulates analog color negative film + photographic
paper when developing RAW camera files. It decodes RAW images with LibRaw,
runs them through a GLSL fragment-shader pipeline that reproduces film/paper
characteristic curves (derived from real spectral CSV data for specific film
stocks), and displays the result live via an ImGui control panel, with a
"Save" button that exports an 8-bit PNG.

## Build

The project has **two parallel build systems** that must be kept in sync
manually if source files change:

- **Visual Studio** (Windows): `ra5.sln` → `ra5/ra5.vcxproj`. Links against
  prebuilt static libs in `lib/` (`libraw.lib`, `glew32.lib`, `glfw3.lib`,
  `opengl32.lib`) and headers in `include/`.
- **CMake** (cross-platform): top-level `CMakeLists.txt` → `add_subdirectory(ra5)`
  → `ra5/CMakeLists.txt`. Depends on system `OpenGL`, `glfw3`, `GLEW` via
  `find_package`, and builds `LibRaw` from the `include/LibRaw-cmake` /
  `include/LibRaw` git submodules.

Caveats observed in this checkout (verify before assuming the CMake build
works out of the box):
- Submodules are not initialized by default — run
  `git submodule update --init --recursive` first, or `add_subdirectory(include/LibRaw-cmake)`
  fails because the directory is empty.
- The top-level `CMakeLists.txt` does a non-optional
  `include(CMake/Utils.cmake)`, but no `CMake/` directory exists in the repo
  (only `cmake/` is even mentioned, in `.gitignore`) — a fresh `cmake -S . -B build`
  currently fails at that line. Confirm whether this file needs to be added
  before relying on the CMake path.
- On Linux you also need the system dev packages for OpenGL/GLX, GLFW3, and
  GLEW for `find_package` to succeed.

There is no test suite, linter config, or CI workflow in this repo.

## Runtime layout (paths are relative to CWD)

The binary resolves several paths relative to the process's working
directory, not the executable's location, so **run it from the `ra5/`
directory** (or wherever `data/`, `shaders/`, `input/`, `output/` are
colocated):
- `./input` — directory of RAW files to iterate over (must exist and be
  populated; the file list order comes from `fs::directory_iterator`, which
  is not sorted).
- `./output` — where `Save` writes `<filename>.png`.
- `./shaders/proccess.{vs,fs}` and `./shaders/display.{vs,fs}` — loaded at
  startup, not hot-reloaded.
- `./data/film/negative/<stock>/*.csv` — spectral data per film stock (see
  Architecture below). `FilmProfile` also unconditionally reads
  `./data/film/negative/generic_a/dye_density_{c,m,y}.csv` for dye curves
  regardless of which stock is loaded.

## Architecture

The pipeline is split between a **CPU setup stage** (per-image, per-stock)
and a **GPU per-pixel stage** (every frame), and the two are not fully
symmetric — some tonemap logic exists in both `color.hpp` (CPU, largely
unused/experimental) and `proccess.fs` (GPU, what actually runs):

- **`ra5/main.cpp`** — app entry point and the only real "outer loop":
  - Outer `while`: for the current `image_index`, opens the RAW file with
    LibRaw (fixed dev params: 16-bit output, no camera/auto WB, output color
    space `5` = XYZ, linear gamma), applies a baseline-exposure-derived
    scale correcting the 0.09→0.18 mid-grey point, and converts to a
    `glm::vec3` buffer (`negative`) in Rec2020 primaries (or luma-only if
    the RAW is monochrome).
  - Inner `while`: per-frame ImGui panel (Save / image index / film-emulation
    toggle / exposure / contrast / temp / tint / saturation / red-gamma /
    blue-gamma / dmax sliders) driving uniforms into two shader passes:
    1. `proccess` shader renders `negative_texture` → `positive_texture` via
       an offscreen `FrameBuffer` (this is where all the film/paper math
       happens — see `proccess.fs`).
    2. `display` shader renders `positive_texture` to the default framebuffer,
       centered and aspect-corrected for the window.
  - Changing `image_index` (via the input box or clamping) breaks the inner
    loop and reloads the next RAW file.

- **`ra5/color.hpp`** — CPU-side colorimetry, loaded once per run:
  - CIE D65 illuminant and CIE 1931 XYZ color-matching-function tables
    (`d65[]`, `cie_xyz_bar[]`), plus fixed Rec.709/Rec.2020 ↔ XYZ matrices.
  - `load_from_csv` / `sample` / `inverse_sample` — generic loader + binary-search
    interpolation over `(x, y)` CSV curves.
  - `FilmProfile(path)` and `PaperProfile(path)` — load a film/paper stock's
    log spectral sensitivity curves (R/G/B), characteristic density curves
    (R/G/B), and dye-density curves (C/M/Y + min), then integrate them
    against D65 × CMF to derive `sens_to_xyz`/`xyz_to_sens` and
    `dye_to_xyz`/`xyz_to_dye` 3×3 matrices. `main.cpp` currently only
    constructs one `FilmProfile` (`kodak_vision3_500t`, hardcoded) and never
    constructs a `PaperProfile`.
  - `to_log`/`to_lin`/`symetric_filmic_saturator`/`vp_tonemap`/`paper_tonemap`
    are CPU equivalents of the shader math; not on the active render path
    (the shader path in `proccess.fs` is what's actually used per-frame).

- **`ra5/shader.hpp`** — thin RAII wrappers: `Shader`, `ShaderProgram` (compiles
  from a file path — no hot reload, no include system), `set_uniform`
  overloads by type, `ScreenFillingTri` (oversized triangle trick for a
  full-screen pass), `Texture` (RGBA32F, mipmapped, clamp-to-border),
  `FrameBuffer`, and `copy()` (readback via `glGetTexImage`, used by Save).

- **`ra5/shaders/proccess.fs`** — the actual per-pixel pipeline, in order:
  film emulation when enabled (desaturate toward a mono weighted average,
  optional tungsten-balance color correction, `film_curve` — a `tanh`-shouldered
  log curve modeling C-41 characteristic response), gamma-compensation +
  white balance (`gamma_comp`, `cmy` uniforms) + exposure, `tonemap` (log →
  `paper_curve` → linear, another `tanh`-shouldered curve using `dmax`),
  saturation mix, then Rec2020→Rec709 conversion and 2.2 gamma encode for
  display/export.

- **`ra5/shaders/display.fs`** — separate, simpler pass: just centers and
  aspect-corrects the processed texture in the window (`tex_res` vs `res`).

- **`ra5/data/film/negative/<stock>/`** — one directory per emulated film
  stock (e.g. `kodak_portra_160`, `kodak_vision3_500t`, `fujifilm_xtra_400`),
  each with `log_sensitivity_{r,g,b}.csv`, `density_curve_{r,g,b}.csv`,
  `dye_density_{min,mid,c,m,y}.csv` (not all stocks have all dye channels —
  some rely on `generic_a`'s C/M/Y), and an `info.txt`. Adding a new film
  stock means adding a matching directory with the same CSV set.
