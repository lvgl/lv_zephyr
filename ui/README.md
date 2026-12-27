# ui/

A small [LVGL Pro](https://lvgl.io/pro) project. The UI is described in LVML (LVGL's XML),
and the C code next to it is generated from that. The Zephyr build compiles the C code,
so you need LVGL Pro only to change the UI.

It is an example room controller with two screens. Read the files in this order:

1. `screens/home.xml`: the first screen, which `src/main.c` loads. The gear button opens
   `screens/settings.xml`.
2. `components/`: the parts of the screens. `box`, `card` and `icon_button` are the basic
   ones, the others are built from them.
3. `globals.xml`: the sizes, colors, fonts, images, styles and data that all of them share.
4. `project.xml`: the supported display sizes, called targets.

Files named `*_gen.*` and `*_data.c`, and the images in `images/png/`, are generated. Do
not edit them, they are overwritten each time.

## Display sizes

| Target | Size | Fonts and images | Layout |
|--------|------|------------------|--------|
| `small` | 320x240 | compact | dial on the left |
| `square` | 400x400 | compact | dial on the top |
| `medium` | 800x480 | medium | dial on the left |
| `large_portrait` | 480x720 | medium | dial on the top |
| `large_landscape` | 1280x720 | large | dial on the left |

A display does not need to have exactly one of these sizes, because the layout stretches.

There are two ways to select the target:

- **Automatic, the default.** All targets are in the firmware. When the UI starts,
  `find_target()` in `ui.c` reads the display size and picks one:

  | Display | Target |
  |---------|--------|
  | width up to 320, or height up to 240 | `small` |
  | as tall as wide | `square` |
  | taller than wide | `large_portrait` |
  | wide, height 600 or more | `large_landscape` |
  | wide, height 480 to 599 | `medium` |
  | any other, such as 480x272 | `small` |

  The first row that matches is used.

- **Fixed, to save flash.** Choose the target in Kconfig, for example with
  `CONFIG_UI_TARGET_MEDIUM=y` in `boards/<board>.conf`. The main `CMakeLists.txt` passes it
  to the UI as `UI_COMPILE_TARGET`. Only this target is compiled in, and `find_target()`
  is not used.

If you add or rename a target in `project.xml`, update `find_target()`, and the lists in
the main `Kconfig` and `CMakeLists.txt` too.

## Theme and animations

`project.xml` selects LVGL's simple theme. It adds almost no style, so the look comes from
this project. The generated `ui_init_gen()` turns the theme on, so it needs
`LV_USE_THEME_SIMPLE`, which LVGL enables by default.

- **Transitions** animate a state change: a pressed button, a switch, the dark mode. They
  are the `<transition>` elements in the styles.
- **Timelines** play a sequence: the cards and rows that slide in, the floating weather
  image. They are in `<animations>`.

The weather image moves all the time. To let a slow device rest, remove
`<play_timeline_event>` from `components/weather_card.xml`.

## Use the data from C

The data is in subjects, see `<subjects>` in `globals.xml`. When you write a subject, the
UI updates itself:

```c
lvgl_lock();
lv_subject_set_int(room_temp, 21);
lvgl_unlock();
```

## Change the UI

After you change the XML, check it and generate the C code again. Run these from the
repository root:

```sh
npx @lvgl/lvglpro validate ui
npx @lvgl/lvglpro login         # once, `generate` needs it
npx @lvgl/lvglpro generate ui
npx @lvgl/lvglpro run-all-tests ui   # optional, runs the tests in ui/tests
```

You can also open this folder in the LVGL Pro Editor. AI agents should start with
[`AGENTS.md`](AGENTS.md). For all the commands, see the
[CLI docs](https://lvgl.io/docs/pro/cli).
