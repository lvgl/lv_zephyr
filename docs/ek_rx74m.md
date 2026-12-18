# EK-RX74M

The [EK-RX74M](https://www.renesas.com/en/design-resources/boards-kits/ek-rx74m) is Renesas's evaluation kit
for the RX74M, the RX74N with EtherCAT and a second Ethernet channel. The app runs on it as on the
[EK-RX74N](ek_rx74n.md), with the same SparkFun COM-28379 display, but the board is a different PCB, so the
display is wired to other pins.

## Board setup

The debugger, the console and the flashing are the EK-RX74N's: **SW6** both OFF, flashing through
**USB DEBUG1** with `rfp-cli`, and the console on **USB SERIAL** (J27) at 115200 baud. See
[the EK-RX74N's setup](ek_rx74n.md#board-setup).

**The display** is wired to the breakout pin headers J1 and J3, as the table below lists. It uses the same MCU
pins as on the EK-RX74N, at other header positions: on this board PA04 to PA07 go to an Ethernet PHY and P201
to the microSD slot, so both boards use pins this board can spare. Power the module from 3.3 V, as on
the EK-RX74N: no header carries 5 V as shipped, and the module's regulator works in dropout.

## Wiring

| Module | Header pin | MCU pin |
|---|---|---|
| VCC | J1-1 | 3.3 V |
| GND | J1-39 | GND |
| LED | J1-2 | 3.3 V (backlight) |
| SCK | J3-9 | P506 (RSPCK2-B) |
| SDI (MOSI) | J3-7 | P504 (MOSI2-B) |
| SDO (MISO) | J3-8 | P505 (MISO2-B, unused: the display is write-only) |
| CS | J3-10 | P507 (GPIO) |
| D/C | J3-17 | P806 (GPIO) |
| RESET | J3-3 | P500 (GPIO) |
| T_CLK | J1-23 | P208 (RSPCK1-D) |
| T_DIN | J1-24 | P209 (MOSI1-D) |
| T_DO | J1-25 | P210 (MISO1-D) |
| T_CS | J1-26 | P211 (GPIO) |
| T_IRQ | J3-13 | P802 (IRQ2) |

The module's spec asks for 3.6 V to 5.5 V on VCC, but its regulator works from 3.3 V. The signal pins take
3.3 V only.

## Build, flash, and watch the console

```sh
west build -p -b ek_rx74m
west flash
python3 -m serial.tools.miniterm /dev/ttyUSB0 115200
```

## What differs from the EK-RX74N

Only the chip: [boards/pre-shield-overlays/ek_rx74m.overlay](../boards/pre-shield-overlays/ek_rx74m.overlay)
adds the nodes of [modules/renesas_rx](../modules/renesas_rx/README.md) for the RX74M, whose ports and pin
interrupts are the RX74N's. The shield's `boards/ek_rx74m.overlay` includes the EK-RX74N's, so the display,
the touch, the buffers, the input mode and the benchmark are as [on the EK-RX74N](ek_rx74n.md#what-happens).
