# EK-RX74N

The [EK-RX74N](https://www.renesas.com/en/design-resources/boards-kits/ek-rx74n) is Renesas's evaluation kit
for the RX74N (RXv3 core at 600 MHz, 1 MB MRAM, 1.6 MB SRAM). The board has no display of its own: this app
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
  J1-J3, as the table in
  [boards/shields/sparkfun_com28379/boards/ek_rx74n.overlay](../boards/shields/sparkfun_com28379/boards/ek_rx74n.overlay)
  lists. Power it from 3.3 V: no header carries 5 V as shipped, and the module's regulator works in dropout.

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

- **`spi0`** (RSPIA0) runs Renesas's SPI_B driver at 37.5 MHz (150 MHz / 4), well above the ILI9341's rated
  10 MHz, but clean on this module and wiring. DMA channels 0 and 1 move the data, instead of an interrupt
  for every byte.
- **The ILI9341** sits behind Zephyr's MIPI DBI driver on `spi0`, with the chip select, D/C and reset on
  GPIOs.
- **Rotation 270 with h-mirror** turns the portrait panel to landscape. Rotation 90 alone shows a mirrored
  image on this panel.

- **`spi1`** (RSPIA1) talks to the XPT2046 at 1 MHz (it's rated for 2.5 MHz), with interrupts: its
  transfers are a few bytes long. Its pen interrupt output, T_IRQ, goes to P201, which is IRQ9.
- **The touch driver** is a copy of Zephyr's in [modules/xpt2046](../modules/xpt2046/README.md), changed to
  read the position every 10 ms while the panel is pressed. It averages 4 readings, and ignores those at
  light pressure, which are off by tens of pixels as a finger lands or lifts.
- **Input events go straight to LVGL** (`CONFIG_INPUT_MODE_SYNCHRONOUS`, in the shield's
  `boards/ek_rx74n.conf`). Zephyr's input thread runs at the lowest priority: while LVGL renders, its
  queue fills, and touch events are dropped, releases too.

LVGL renders into a buffer a tenth of the screen in size (15 KB), and sends each part to the display when
it's drawn. A full frame is 150 KB (320 x 240 x 2 bytes), about 33 ms on the SPI, longer than it takes to
render. So the shield's `boards/ek_rx74n.conf` gives LVGL two buffers and a flush thread
(`CONFIG_LV_Z_DOUBLE_VDB`, `CONFIG_LV_Z_FLUSH_THREAD`): it renders into one while the DMA sends the other.

The console runs Zephyr's shell (the `uart:~$` prompt). Its input is unreliable on this board: after a fast
burst of characters (pasting, or typing too quickly) the console stops receiving until a reset. Zephyr
v4.5.0's UART driver for the RX74N doesn't clear the receiver's overrun error and gets stuck.
