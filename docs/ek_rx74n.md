# EK-RX74N

The [EK-RX74N](https://www.renesas.com/en/design-resources/boards-kits/ek-rx74n) is Renesas's evaluation kit
for the RX74N (RXv3 core at 600 MHz, 1 MB MRAM, 1.6 MB SRAM). The board has no display of its own.

## Running LVGL without a display

Zephyr v4.5.0 supports the board with its UART console and GPIOs, which is enough to run LVGL. The build
renders the app into RAM and hands each frame to a dummy display that drops it. This verified that the
toolchain, flashing and the console work, and how fast LVGL renders on the RX74N in theory.

### Board setup

- **Flashing** goes through the on-board E2 emulator, on the **USB DEBUG1** connector. Set both switches of
  **SW6** to OFF to enable it (the board ships with SW6-1 ON, and then DEBUG1 doesn't show up on USB).
- **The console** (UART12, 115200 baud) goes through the FTDI USB serial converter on the **USB SERIAL**
  connector (J27, USB-C).
- `west flash` uses the [Renesas Flash Programmer](https://www.renesas.com/en/software-tool/renesas-flash-programmer-programming-gui)
  command line tool, `rfp-cli`, which must be on your `PATH`.

### Build, flash, and watch the console

```sh
west build -p -b ek_rx74n
west flash
python3 -m serial.tools.miniterm /dev/ttyUSB0 115200
```

### What happens

Zephyr's LVGL module initializes LVGL and the display chosen as `zephyr,display` in the devicetree before
`main()` runs. Here that display is the `zephyr,dummy-dc` node of
[boards/ek_rx74n.overlay](../boards/ek_rx74n.overlay), 320x240. `main()` builds the widgets demo
and runs LVGL's timer handler in a loop.

With no screen to show it on, LVGL's performance monitor prints to the console once a second
([boards/ek_rx74n.conf](../boards/ek_rx74n.conf)):

```
*** Booting Zephyr OS build v4.5.0 ***
...
82084 free bytes, 44860 allocated bytes, overhead = 4124 bytes (3.1%)
sysmon: 23 FPS (refr_cnt: 7 | redraw_cnt: 1), refr 17ms (render 54ms | flush 1ms), CPU 81%
sysmon: 29 FPS (refr_cnt: 9 | redraw_cnt: 0), refr 1ms (render 0ms | flush 0ms), CPU 7%
```

- The heap lines show LVGL's memory pool (128 KB) once the demo has built its screens.
- `redraw_cnt` is the number of frames drawn in that second. `render` and `flush` are the average time per
  frame spent drawing it and sending it to the display, and `CPU` is the load.
- The first frame takes about 55 ms to render. After that the demo doesn't change, so nothing is redrawn:
  the "FPS" then only counts LVGL's refresh timer finding nothing to do.

The console also runs Zephyr's shell (the `uart:~$` prompt between the lines). Its input is unreliable on
this board: after a fast burst of characters (pasting, or typing too quickly) the console stops receiving
until a reset. Zephyr v4.5.0's UART driver for the RX74N doesn't clear the receiver's overrun error and gets stuck.
