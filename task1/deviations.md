# Task 1: LibreSprite Build & Infrastructure Deviations

## 1. Project & Infrastructure Baseline

- **Project:** [LibreSprite](https://github.com/LibreSprite/LibreSprite) (GPL-2.0)
- **Upstream Commit:** `5f8c7ed90` (`master`, reporting `LibreSprite 1.3-dev (local build)`)
- **Submodules:** `third_party/simpleini` and `src/flic` (both referenced via absolute GitHub HTTPS URLs in `.gitmodules`)
- **Host / VM Environment:**
  - **OS:** Debian GNU/Linux 13 (trixie)
  - **Kernel / Architecture:** `6.12.117+deb13-arm64` (`aarch64` / ARM64 on Parallels VM)
  - **Compiler:** `g++ (Debian 14.2.0-19) 14.2.0`
  - **CMake:** `4.4.5` (Kitware ARM64 Linux release)
  - **Ninja:** `1.12.1`

---

## 2. Summary of Deviations from `INSTALL.md`

| Area | Official `INSTALL.md` | Actual Requirement on Debian 13 ARM64 | Reason |
| :--- | :--- | :--- | :--- |
| **CMake version** | CMake 3.4+ installed via `apt-get install cmake` | Purge Debian's `cmake`, install Kitware `cmake-4.4.5-linux-aarch64.sh` to `/usr/local/`, and omit `cmake` from `apt-get install` | Current `master` (`5f8c7ed90`) requires CMake 4.x, which is newer than Debian 13's packaged version. Omitting `cmake` from the dependency install prevents `apt` from reinstalling an older binary into `/usr/bin/cmake`. |
| **C++ standard** | GCC 8.5+ with C++14 support | Compiles with `-std=c++20` (GCC 14.2.0) | Upstream `CMakeLists.txt` has moved past C++14 to C++20 without updating `INSTALL.md`. |
| **Missing Debian package** | Lists 14 Debian packages (OpenSSL listed only for Windows/MSYS2) | Must add `libssl-dev` | Required on `master` for HTTPS scripting support. |
| **Optional codecs** | `libwebp` not listed in Debian `apt-get` command | System `libwebp` auto-detected | CMake automatically enables WebP support when present. |
| **Build caching & C++20 module scanning** | Plain `cmake -G Ninja ..` | Install `ccache` and pass `-DCMAKE_C_COMPILER_LAUNCHER=ccache`, `-DCMAKE_CXX_COMPILER_LAUNCHER=ccache`, and `-DCMAKE_CXX_SCAN_FOR_MODULES=OFF` | Cold compilation takes ~7m 10s on the ARM64 VM. With CMake 4.4.5, default C++20 module scanning injects `-fmodules-ts`, which `ccache` rejects as uncacheable (99.23% bypass rate: 1,282/1,292 calls skipped). Disabling module scanning restored 100% cacheability (592/592 cacheable calls). |
| **Headless CLI execution** | Not documented | `--batch` / `-b` / `--shell` auto-set `SDL_VIDEODRIVER=dummy`; `--version` runs headlessly with `SDL_VIDEODRIVER=dummy` | Verified in `src/she/sdl2/she.cpp`, enabling headless runtime smoke tests without X11/Wayland. |

---

## 3. Reproducible Build & Verification Sequence

### Environment Check

```bash
uname -m && g++ --version | head -n 1
```

### Deviation: Replace Debian's `cmake` with Kitware CMake 4.4.5 (ARM64)

```bash
sudo apt-get purge -y cmake
wget [https://github.com/Kitware/CMake/releases/download/v4.4.5/cmake-4.4.5-linux-aarch64.sh](https://github.com/Kitware/CMake/releases/download/v4.4.5/cmake-4.4.5-linux-aarch64.sh)
chmod +x cmake-4.4.5-linux-aarch64.sh
sudo ./cmake-4.4.5-linux-aarch64.sh --skip-license --prefix=/usr/local/ --exclude-subdir
rm cmake-4.4.5-linux-aarch64.sh
```

### Official: Clone Source and Submodules

```bash
git clone --recursive [https://github.com/LibreSprite/LibreSprite](https://github.com/LibreSprite/LibreSprite)
cd LibreSprite
```

### Deviation: Install Dependencies Without `apt`'s `cmake`, Adding `libssl-dev` and `ccache`

```bash
sudo apt-get install -y g++ libfreetype6-dev libgif-dev libgtest-dev libjpeg-dev \
  libpixman-1-dev libpng-dev libsdl2-dev libsdl2-image-dev libtinyxml2-dev \
  libnode-dev ninja-build zlib1g-dev libarchive-dev libssl-dev ccache
```

### Official: Create Build Directory

```bash
mkdir build && cd build
```

### Deviation: Configure with `ccache` Launchers and Module Scanning Disabled

```bash
cmake .. -G Ninja \
  -DCMAKE_C_COMPILER_LAUNCHER=ccache \
  -DCMAKE_CXX_COMPILER_LAUNCHER=ccache \
  -DCMAKE_CXX_SCAN_FOR_MODULES=OFF
```

### Official: Compile the Main Binary

```bash
ninja libresprite
```

### Verify CLI, Interactive GUI, and Headless Execution

```bash
# CLI version check (works headlessly with SDL_VIDEODRIVER=dummy)
SDL_VIDEODRIVER=dummy ./bin/libresprite --version

# Headless batch load/export smoke test (from repo root)
./build/bin/libresprite --batch data/skins/default/sheet.png --save-as /tmp/smoke.png
test -s /tmp/smoke.png

# Interactive GUI launch (on VM desktop)
./build/bin/libresprite
```

Running `ninja install` is not required: `./build/bin/libresprite` runs directly out of the build directory alongside its bundled `build/bin/data/` assets.

---

## 4. Upstream Test-Suite Deviations (`ENABLE_TESTS=ON`)

`INSTALL.md` only documents building the main binary with `ENABLE_TESTS=OFF` (the default). Configuring `5f8c7ed90` with `-DENABLE_TESTS=ON` and building all targets failed on **29 of 36** test targets out of the box on Debian 13 ARM64 with GNU `ld` and GCC 14.2.0 due to five upstream issues:

1. **Android-only logging leak in `base-lib` (`src/base/log.cpp`):**
   `LOG()` unconditionally called `she::log(buf)`, even though `she::log()` in `src/she/sdl2/she.cpp` is active only under `#if defined(ANDROID)` and is an empty no-op on Linux. Because `base` tests do not link `libshe.a`, all 11 `base` test binaries failed with `undefined reference to she::log`. Guarding the call with `#if defined(ANDROID)` fixed all 11 `base` tests.
2. **`int main()` compiled directly into `libshe.a` (`src/she/sdl2/she.cpp`):**
   `libshe.a` defined `main()`, which unconditionally called `SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)` and delegated to `app_main()`. Any test transitively linking `she`—including `doc-lib` tests—collided with GoogleTest's `main()` (`multiple definition of main` / `undefined reference to app_main`). Extracting `main()` into a separate `OBJECT` library (`src/she/sdl2/she_main.cpp`, target `she-main`) linked only by the `libresprite` executable restored headless `doc-lib` test linking without changing GUI startup.
3. **Missing `X11_Xi_LIB` on `she` target (`src/she/CMakeLists.txt`):**
   `sdl2_display.cpp` calls `XFreeDeviceList` (`libXi`), but `she` did not declare `${X11_Xi_LIB}` in `target_link_libraries(she ...)`. In test link commands, `${PLATFORM_LIBS}` placed `libXi.so` before `libshe.a`, causing GNU `ld` left-to-right resolution to fail. Adding `${X11_Xi_LIB}` to `she` fixed the link order.
4. **`FindTests.cmake` truthiness bug (`cmake/FindTests.cmake`):**
   `list(FIND dependencies she link_with_she)` returns `-1` when not found, which CMake evaluates as truthy in `if(link_with_she)`, erroneously applying `-DLINKED_WITH_SHE` to tests. With `main()` moved out of `libshe.a`, this block was removed.
5. **Upstream C++ API drift and monolithic `app-lib` coupling:**
   - **Fixed in `doc` layer:** `src/doc/image_tests.cpp` (missing `.get()` on `std::unique_ptr<doc::Image>`), `src/doc/sprite_tests.cpp` (raw `Cel*` migrated to `std::shared_ptr<Cel>`), and `src/doc/remap_tests.cpp` (private `Palette` constructor migrated to `Palette::create()`).
   - **Filtered out (12 legacy targets):** `render_tests`, `accelerator_ui_tests`, `grid_ui_tests`, `file_tests`, `split_filename_tests`, `extension_format_tests`, `color_tests`, `document_api_tests`, `document_range_tests`, `errno_tests`, `filename_formatter_tests`, and `ini_file_tests` were excluded via `BROKEN_UPSTREAM_TESTS` in `cmake/FindTests.cmake` due to stale Aseprite-era APIs and monolithic `libapp-lib.a` dependencies across `ui-lib` and `doc-lib`.

### Verified Headless Test Baseline (`fix/headless-tests`)

With these fixes applied on branch `fix/headless-tests`:

- **Unit tests:** `24/24` passing headlessly (`DISPLAY="" ctest --test-dir build --output-on-failure`) across `base` (11), `gfx` (6), `doc` (5), `render` (1), and `css` (1).
- **Runtime smoke test:** `--version` and `--batch` PNG load/save pass headlessly with `SDL_VIDEODRIVER=dummy`.
