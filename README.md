# LVGL on Zephyr RTOS

[![CI](https://github.com/lvgl/lv_zephyr/actions/workflows/ci.yml/badge.svg)](https://github.com/lvgl/lv_zephyr/actions/workflows/ci.yml)

Get an [LVGL](https://lvgl.io/) application running on [Zephyr RTOS](https://zephyrproject.org/)
in minutes — on your PC (no hardware needed) or on a supported development board.

This repository is a self-contained Zephyr
[workspace application](https://docs.zephyrproject.org/latest/develop/application/index.html#zephyr-workspace-application):
cloning it and running `west update` fetches Zephyr and every module needed to build,
so you do **not** need a pre-existing Zephyr installation or any extra tooling.

## Prerequisites

You'll need a working Zephyr development environment. Follow the official
[Zephyr Getting Started Guide](https://docs.zephyrproject.org/latest/develop/getting_started/index.html)
and complete these sections:

1. **Select and Update OS** and **Install dependencies** — the host tools
   (CMake, Python, and the devicetree compiler).
2. **Get Zephyr and install Python dependencies** — a virtual environment,
   `west`, the Zephyr CMake package, and Zephyr's Python dependencies.
3. **Install the Zephyr SDK** — the
   [compiler toolchains](https://docs.zephyrproject.org/latest/develop/toolchains/zephyr_sdk.html).

In section 2 you can skip sub-step 4 ("Get the Zephyr source code"): this
repository is already its own west workspace, so `west init`/`west update` are
covered by the [Quick start](#quick-start) below. Running it anyway is harmless.

To run the simulator on your PC, you also need SDL2
(`sudo apt install libsdl2-dev` on Ubuntu/Debian).

## Quick start

```sh
git clone https://github.com/lvgl/lv_zephyr.git
cd lv_zephyr

# Initialize the west workspace inside the repository
# and download Zephyr + modules into deps/
west init -l manifest
west update
```

Everything stays inside your clone: the code you edit is tracked by git, and
everything west downloads goes to the git-ignored `deps/` folder:

```
lv_zephyr/            # your clone — the whole workspace lives in here
├── CMakeLists.txt    # application build
├── prj.conf          # Zephyr configuration
├── ui.conf           # LVGL configuration, written by the LVGL Pro Editor
├── configs/          # the LVGL options the Editor turns into ui.conf
├── boards/           # per-board defaults (.cmake), Kconfig (.conf) and DTS overlays (.overlay)
├── src/main.c        # application entry point
├── ui/               # your UI, e.g. exported from the LVGL Pro Editor
├── manifest/west.yml # west manifest: pins Zephyr and the modules to fetch
└── deps/             # auto-downloaded by west — git-ignored, don't edit
    ├── zephyr/       # Zephyr RTOS
    ├── modules/      # LVGL and vendor HALs
    └── bootloader/   # MCUboot (used by ESP32 targets)
```

> [!NOTE]
> `west update` downloads Zephyr and the vendor HALs for all supported boards
> (a few GB). If you only target one board, you can trim the
> `name-allowlist` in [manifest/west.yml](manifest/west.yml) before running
> it.

## Run on your PC (simulator)

```sh
west build -b native_sim/native/64 -t run
```

A window opens showing the LVGL widgets demo:
clicks act as touch input, and the Zephyr shell is available in the terminal.

## Run on a development board

| Board | Build command |
|-------|---------------|
| [EK-RA8D1](https://www.renesas.com/en/products/microcontrollers-microprocessors/ra-cortex-m-mcus/ek-ra8d1-evaluation-kit-ra8d1-mcu-group) | `west build -p -b ek_ra8d1` |
| [EK-RA6M3](https://www.renesas.com/en/products/microcontrollers-microprocessors/ra-cortex-m-mcus/ek-ra6m3-evaluation-kit-ra6m3-mcu-group) | `west blobs fetch hal_renesas`, then `west build -p -b ek_ra6m3` |
| [EK-RA8D2](https://www.renesas.com/en/products/microcontrollers-microprocessors/ra-cortex-m-mcus/ek-ra8d2-evaluation-kit-ra8d2-mcu-group) | `west build -p -b ek_ra8d2/r7ka8d2kflcac/cm85` |
| [EK-RX74N](https://www.renesas.com/en/design-resources/boards-kits/ek-rx74n) with a SparkFun COM-28379 display ([setup](docs/ek_rx74n.md)) | `west build -p -b ek_rx74n` |
| [EK-RX74M](https://www.renesas.com/en/design-resources/boards-kits/ek-rx74m) with a SparkFun COM-28379 display ([setup](docs/ek_rx74m.md)) | `west build -p -b ek_rx74m` |
| [STM32U5G9J-DK2](https://www.st.com/en/evaluation-tools/stm32u5g9j-dk2.html) | `west build -p -b stm32u5g9j_dk2` |
| [FRDM-MCXN947](https://www.nxp.com/design/design-center/development-boards-and-designs/FRDM-MCXN947) | `west build -p -b frdm_mcxn947/mcxn947/cpu0` |
| [MIMXRT1170-EVK](https://www.nxp.com/design/design-center/development-boards-and-designs/MIMXRT1170-EVK) | `west build -p -b mimxrt1170_evk@B/mimxrt1176/cm7` |
| [M5Stack Core2](https://shop.m5stack.com/products/m5stack-core2-esp32-iot-development-kit-v1-1) | `west blobs fetch hal_espressif`, then `west build -p -b m5stack_core2/esp32/procpu` |

Boards that need a display shield select it in `boards/<board>.cmake`, so you
don't need a `--shield` flag. ESP32 builds (M5Stack Core2) also need the
`esptool` Python package on your PATH. `west packages pip --install` installs
it with the rest of Zephyr's Python dependencies.

Then flash and (optionally) debug:

```sh
west flash
west debug
```

To add another board, add its HAL module to the `name-allowlist` in
[manifest/west.yml](manifest/west.yml) and run `west update`. Put
board-specific settings in `boards/<board>.conf` (Kconfig), `boards/<board>.overlay`
(devicetree) and `boards/<board>.cmake` (CMake variables, such as the default
`SHIELD`).

## Run LVGL's benchmark

To measure how fast LVGL renders on a board, build it with
[`configs/benchmark.conf`](configs/benchmark.conf), on any board, the simulator
included:

```sh
west build -p -b <board> -- -DEXTRA_CONF_FILE=configs/benchmark.conf
west flash
```

On the simulator, run it with `west build -t run` instead of `west flash`.
`main()` then starts LVGL's benchmark demo instead of the widgets demo, and
LVGL's log is on for the results. The benchmark runs its scenes one after
another, about a minute in all, then shows a summary on the display and prints
it to the console:

```
Benchmark Summary (9.6.0 )
Name, Avg. CPU, Avg. FPS, Avg. time, render time, flush time
Empty screen, 27%, 18, 49, 11, 38
...
All scenes avg.,42%, 24, 32, 22, 10
```

The times are averages per frame, in ms: the time is the rendering plus the
part of the flush LVGL waits for. An exported UI in `ui/` takes precedence over
the benchmark, as over the widgets demo.

## Make it your own

Design your UI in the [LVGL Pro Editor](https://lvgl.io/pro) and export the C
code into the `ui/` folder. When `ui/CMakeLists.txt` exists, the build links
the UI and [src/main.c](src/main.c) calls `ui_init()`. To show a screen,
uncomment the example call in `main.c` and use your screen's create function:

```c
lv_screen_load(your_screen_create());
```

Until `ui/CMakeLists.txt` exists, `main.c` runs the LVGL widgets demo. The display,
input devices and LVGL itself are initialized automatically by Zephyr from the
devicetree before `main()` runs.

## Configuration

The configuration is split into three files. Zephyr merges them in this order,
so a later file wins:

1. [`prj.conf`](prj.conf): Zephyr settings, such as logging, the shell, and the
   LVGL memory pool (`CONFIG_LV_Z_MEM_POOL_SIZE`).
2. `boards/<board>.conf`: settings for one board, picked by `-b <board>`.
3. [`ui.conf`](ui.conf): LVGL options, such as fonts, widgets and monitors.

When you create a project with the LVGL Pro Editor, you pick options, and the
Editor overwrites `ui.conf` with them. It builds the file from
[`configs/zephyr.defconfig`](configs/zephyr.defconfig) and the options in
[`configs/fragments/`](configs/fragments/) (performance monitor, logging,
asserts, redraw debug). The default `ui.conf` is `zephyr.defconfig` plus the
performance monitor and the fonts the widgets demo uses.

You can also edit these files by hand, or use `west build -t menuconfig`.
Tune `CONFIG_LV_Z_MEM_POOL_SIZE` / `CONFIG_LV_Z_VDB_SIZE` for performance vs.
RAM. See the [LVGL on Zephyr documentation](https://lvgl.io/docs/open/integration/rtos/zephyr)
for details.

## Choosing the LVGL version

LVGL is checked out as a standalone dependency, not through Zephyr's manifest.
By default it pins the exact commit the bundled Zephyr release ships with
(LVGL v9.6.0 for Zephyr v4.5.0). That commit is v9.6.0 plus Zephyr's
`Kconfig.defaults`, so it comes from Zephyr's LVGL fork. To use another
version, set the `url` and `revision` of the `lvgl` project in
[manifest/west.yml](manifest/west.yml):

```yaml
- name: lvgl
  url: https://github.com/zephyrproject-rtos/lvgl
  revision: c9ffd4692de246eb911c7ba49b78a331b2c63c74  # v9.6.0 + Zephyr glue, bundled with Zephyr v4.5.0
  # url: https://github.com/lvgl/lvgl   # …or upstream LVGL with
  # revision: master                     # a tag, branch or commit of your choice
  path: deps/modules/lib/gui/lvgl
```

then run `west update`. Keep in mind that Zephyr's LVGL glue code
(`deps/zephyr/modules/lvgl`) is written against the LVGL version that Zephyr
release was validated with, so versions far away from the default may need
glue adjustments. When bumping the Zephyr revision, update the default LVGL
pin to match the `lvgl` entry in `deps/zephyr/west.yml`.

## Customizing the LVGL build

Kconfig (see [Configuration](#configuration)) is the normal way to configure
LVGL. Occasionally you need to reach past Kconfig into how the LVGL module is
*compiled* — for example when running a custom LVGL revision whose file layout
differs from the one Zephyr bundles (a source it adds or removes), or to force
a single config value regardless of Kconfig. You can do this **without editing
Zephyr or LVGL** using CMake's built-in `CMAKE_PROJECT_INCLUDE`: point it at a
small CMake file and Zephyr runs it once the build's targets exist.

```sh
west build -p -b native_sim/native/64 -- -DCMAKE_PROJECT_INCLUDE=$PWD/zephyr-with-custom-lvgl.cmake
```

This repository ships a ready-to-edit
[`zephyr-with-custom-lvgl.cmake`](zephyr-with-custom-lvgl.cmake) with the
patterns below. The file runs with LVGL's build targets available, so it can add
or remove sources, or override a configuration value. The two relevant targets
are `modules__lvgl` (the static library that compiles LVGL's own sources) and
`app` (where the demos and your UI code are compiled).

**Override a config value (clean — no source edits).** LVGL resolves every
option with an `#ifndef LV_X` guard, so a `-D` define supplied here is seen
first and *wins* over the Kconfig value. Apply it to whichever target compiles
the code that reads the macro. For example, to force the default theme to dark
mode (read both by the LVGL library and by the widgets demo in `app`):

```cmake
# zephyr-with-custom-lvgl.cmake
if(NOT TARGET modules__lvgl)
  return()   # also fires for Zephyr's internal project(); act only when the target exists
endif()

foreach(tgt modules__lvgl app)
  if(TARGET ${tgt})
    target_compile_definitions(${tgt} PRIVATE LV_THEME_DEFAULT_DARK=1)
  endif()
endforeach()
```

**Add or remove a source** (e.g. to match a custom LVGL revision):

```cmake
# add a file your revision introduced
target_sources(modules__lvgl PRIVATE ${ZEPHYR_LVGL_MODULE_DIR}/src/misc/lv_my_new_file.c)

# remove a file your revision deleted
get_target_property(srcs modules__lvgl SOURCES)
list(FILTER srcs EXCLUDE REGEX "widgets/win/lv_win\\.c$")
set_target_properties(modules__lvgl PROPERTIES SOURCES "${srcs}")
```

> `CMAKE_PROJECT_INCLUDE` is a CMake cache/`-D` argument, not an environment
> variable — use `-- -DCMAKE_PROJECT_INCLUDE=$MY_PATH` and let the shell expand
> your variable. Because it globs/edits the build at configure time, run a clean
> build (`west build -p`) after changing which files LVGL compiles.

## Updating Zephyr

The Zephyr release is pinned by the `revision` of the `zephyr` project in
[manifest/west.yml](manifest/west.yml). To upgrade, bump the revision and run
`west update`.

## Testing

CI ([.github/workflows/ci.yml](.github/workflows/ci.yml)) builds the
application for the simulator and every supported board on each pull
request, and runs a quick self test: the app is built for native_sim with
[tests/self_test.conf](tests/self_test.conf) and run headless.
[tests/self_test.c](tests/self_test.c) checks that the widgets demo's tabview
fills the display, prints `PASS` or `FAIL`, and exits with 0 or 1. To run it
locally:

```sh
west build -p -b native_sim/native/64 -- -DEXTRA_CONF_FILE=tests/self_test.conf
SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software ./build/zephyr/zephyr.exe
```

CI also builds with [tests/dark-theme.cmake](tests/dark-theme.cmake) as
`CMAKE_PROJECT_INCLUDE`, runs with `LV_Z_EXPECT_DARK=1`, and checks that the
screen is dark. This shows the custom-LVGL build hook works.
