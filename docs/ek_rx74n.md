# EK-RX74N

The [EK-RX74N](https://www.renesas.com/en/design-resources/boards-kits/ek-rx74n) is Renesas's evaluation kit
for the RX74N (RXv3 core at 600 MHz, 1 MB MRAM, 1.5 MB SRAM). The board has no display of its own: this app
drives a SparkFun COM-28379, a 2.8" 320x240 TFT with an ILI9341 controller and XPT2046 resistive touch,
wired to its pin headers.

## Board setup

- **Flashing** goes through the on-board E2 emulator, on the **USB DEBUG1** connector. Set both switches of
  **SW6** to OFF to enable it (the board ships with SW6-1 ON, and then DEBUG1 doesn't show up on USB).
- **The console** (UART12, 115200 baud) goes through the FTDI USB serial converter on the **USB SERIAL**
  connector (J27, USB-C).
- `west flash` uses the [Renesas Flash Programmer](https://www.renesas.com/en/software-tool/renesas-flash-programmer-programming-gui)
  command line tool, `rfp-cli`, which must be on your `PATH`.
- **The display** has no connector for the EK-RX74N: wire it with jumper cables to the breakout pin headers
  J1 and J2, as the table below lists. Power it from 3.3 V: no header carries 5 V as shipped, and the module's
  regulator works in dropout.

## Wiring

The pins are the ones the [EK-RX74M](ek_rx74m.md) can spare too, so the same firmware pinout works on both
boards, with the jumpers at other header positions.

| Module | Header pin | MCU pin |
|---|---|---|
| VCC | J2-1 | 3.3 V |
| GND | J2-40 | GND |
| LED | J1-1 | 3.3 V (backlight) |
| SCK | J2-7 | P506 (RSPCK2-B) |
| SDI (MOSI) | J2-31 | P504 (MOSI2-B) |
| SDO (MISO) | J2-32 | P505 (MISO2-B, unused: the display is write-only) |
| CS | J2-20 | P507 (GPIO) |
| D/C | J2-17 | P806 (GPIO) |
| RESET | J2-37 | P500 (GPIO) |
| T_CLK | J1-18 | P208 (RSPCK1-D) |
| T_DIN | J1-35 | P209 (MOSI1-D) |
| T_DO | J1-34 | P210 (MISO1-D) |
| T_CS | J1-23 | P211 (GPIO) |
| T_IRQ | J2-33 | P802 (IRQ2) |

The module's spec asks for 3.6 V to 5.5 V on VCC, but its regulator works from 3.3 V. The signal pins take
3.3 V only.

## Build, flash, and watch the console

```sh
west build -p -b ek_rx74n
west flash
python3 -m serial.tools.miniterm /dev/ttyUSB0 115200
```

The widgets demo shows on the display, in landscape, with LVGL's performance monitor in its corner, and
reacts to touch.

## What happens

[boards/ek_rx74n.cmake](../boards/ek_rx74n.cmake) selects the display as the `sparkfun_com28379` shield, so
the build needs no `--shield` flag. The shield is in [boards/shields](../boards/shields/sparkfun_com28379).

Zephyr's LVGL module initializes LVGL and the display chosen as `zephyr,display` in the devicetree before
`main()` runs. `main()` builds the widgets demo and runs LVGL's timer handler in a loop.

Zephyr v4.5.0 has no driver for the RX74N's SPI (the RSPIA), its DMA controller or its pin interrupts.
They're in [modules/renesas_rx](../modules/renesas_rx/README.md), which the app's `CMakeLists.txt` adds for
every board. [boards/pre-shield-overlays/ek_rx74n.overlay](../boards/pre-shield-overlays/ek_rx74n.overlay)
adds their devicetree nodes, and the shield enables the ones the display and the touch use:

- **`spi2`** (RSPIA2) runs Renesas's SPI_B driver at 25 MHz (150 MHz / 6), well above the ILI9341's rated
  10 MHz, but clean on this module and jumper wiring. The next step, 37.5 MHz, works on this board but not
  on the [EK-RX74M](ek_rx74m.md): there SCK gets extra clock edges, probably reflections on the wiring, and
  the transfers stall. DMA channels 0 and 1 move the data, instead of an interrupt for every byte.
- **The ILI9341** sits behind Zephyr's MIPI DBI driver on `spi2`, with the chip select, D/C and reset on
  GPIOs.
- **Rotation 270 with h-mirror** turns the portrait panel to landscape. Rotation 90 alone shows a mirrored
  image on this panel.

- **`spi1`** (RSPIA1) talks to the XPT2046 at 1 MHz (it's rated for 2.5 MHz), with interrupts: its
  transfers are a few bytes long. Its pen interrupt output, T_IRQ, goes to P802, which is IRQ2.
- **The touch driver** is a copy of Zephyr's in [modules/xpt2046](../modules/xpt2046/README.md), changed to
  read the position every 10 ms while the panel is pressed. It averages 4 readings, and ignores those at
  light pressure, which are off by tens of pixels as a finger lands or lifts.
- **Input events go straight to LVGL** (`CONFIG_INPUT_MODE_SYNCHRONOUS`, in the shield's
  `boards/ek_rx74n.conf`), reported from the driver's context. Otherwise they would go through Zephyr's
  input thread, which runs at the lowest priority: while LVGL renders, its queue would fill, and touch
  events would be dropped, releases too.

LVGL renders into a buffer a tenth of the screen in size (15 KB), and sends each part to the display when
it's drawn. A full frame is 150 KB (320 x 240 x 2 bytes), about 50 ms on the SPI, longer than it takes to
render. So the shield's `boards/ek_rx74n.conf` gives LVGL two buffers and a flush thread
(`CONFIG_LV_Z_DOUBLE_VDB`, `CONFIG_LV_Z_FLUSH_THREAD`): it renders into one while the DMA sends the other.

The console runs Zephyr's shell (the `uart:~$` prompt). Its input is unreliable on this board: after a fast
burst of characters (pasting, or typing too quickly) the console stops receiving until a reset. Zephyr
v4.5.0's UART driver for the RX74N doesn't clear the receiver's overrun error and gets stuck.

## LVGL's benchmark

Built with `configs/benchmark.conf`, as in the [README](../README.md#run-lvgls-benchmark):

```sh
west build -p -b ek_rx74n -- -DEXTRA_CONF_FILE=configs/benchmark.conf
```

The summary with the COM-28379, measured on the EK-RX74M, which runs the same firmware:

```
Benchmark Summary (9.6.0 )
Name, Avg. CPU, Avg. FPS, Avg. time, render time, flush time
Empty screen, 27%, 18, 49, 11, 38
Moving wallpaper, 45%, 18, 51, 20, 31
Single rectangle, 7%, 28, 1, 1, 0
Multiple rectangles, 31%, 28, 23, 6, 17
Multiple RGB images, 14%, 29, 7, 3, 4
Multiple ARGB images, 17%, 29, 7, 4, 3
Rotated ARGB images, 63%, 29, 21, 21, 0
Multiple labels, 35%, 29, 11, 9, 2
Screen sized text, 100%, 7, 131, 129, 2
Multiple arcs, 9%, 28, 1, 1, 0
Containers, 30%, 28, 22, 13, 9
Containers with overlay, 64%, 19, 49, 31, 18
Containers with opa, 38%, 28, 23, 17, 6
Containers with opa_layer, 53%, 28, 31, 28, 3
Containers with scrolling, 68%, 18, 52, 33, 19
Widgets demo, 84%, 20, 44, 36, 8
All scenes avg.,42%, 24, 32, 22, 10
```

Most scenes reach about 28 FPS, near LVGL's refresh period of 33 ms. The scenes that redraw the whole screen
are limited by the SPI, at about 18 FPS: a full frame takes about 50 ms to send.

### Tearing

In the scenes that redraw the whole screen, a diagonal edge between the previous and the new frame shows on
the display for a moment. That is normal for this display, and not a limitation of LVGL. The ILI9341
refreshes the glass from its own frame memory about 70 times a second, line by line in the panel's native
portrait orientation, while the app writes landscape rows into that memory (rotation 270) without knowing
where the refresh is. Where the two cross, part of the glass shows the new frame and part the old, and since
they move at right angles, the edge between them is diagonal. Displays avoid it by timing the writes to the
controller's TE (tearing effect) output, which the COM-28379 doesn't bring out. UIs that redraw small areas,
as most do, hardly show it.
